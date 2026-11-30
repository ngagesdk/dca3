// Vehicle handling: handling.cfg conversion, gearbox and tyre forces, built
// twice from the same engine sources (fixed point / float). The drive model
// is CAutomobile::ProcessControl's wheel section on flat ground: per frame
// CalculateDriveAcceleration -> ProcessWheel x4 -> ApplyAirResistance ->
// ApplyFriction. Compare with compare_vehicle.py; run run_vehicle_test.sh.
#include "common.h"
#include "Vehicle.h"
#include "HandlingMgr.h"
#include "DamageManager.h"
#include "Timer.h"
#include "World.h"
#include "SurfaceTable.h"
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#undef printf

#ifdef GTA_NGAGE
static int g_traps = 0;
void fx::OverflowTrap(const char *w) { if(g_traps++ < 5) fprintf(stderr, "overflow trap: %s\n", w); }
static double D(Real r) { return r.raw / 65536.0; }
#else
static int g_traps = 0;
static double D(Real r) { return r; }
#endif
static double Kg(Real m) { return D(m) * MASS_UNIT_KG; }

// engine statics the code under test reads
Real CTimer::ms_fTimeStep;
bool CWorld::bNoMoreCollisionTorque;

// handling.cfg-style lines (synthetic values in the game's ranges):
// mass, dim x y z, com x y z, %submerged, traction mult/loss/bias, gears,
// max km/h, accel, drive, brake, brake bias, steering lock, susp force/damp, damage mult
struct Car { const char *f[20]; char drive; };
static const Car cars[] = {
	{{ "1200.0", "1.9", "4.4", "1.4", "0.0", "0.0", "-0.15", "70", "0.75", "0.85", "0.52", "4", "160.0", "26.0", "8.0", "0.53", "35.0", "2.4", "0.10", "0.70" }, 'R'},
	{{ "1700.0", "2.2", "5.0", "1.8", "0.0", "0.0", "-0.25", "75", "0.65", "0.80", "0.50", "4", "140.0", "20.0", "7.0", "0.50", "30.0", "1.8", "0.12", "0.50" }, '4'},
	{{ "1400.0", "2.0", "4.6", "1.3", "0.0", "0.2", "-0.10", "70", "0.90", "0.90", "0.48", "5", "200.0", "34.0", "11.0", "0.48", "30.0", "2.6", "0.08", "0.60" }, 'R'},
	{{ "3800.0", "2.6", "7.5", "3.0", "0.0", "0.0", "-0.40", "90", "0.60", "0.75", "0.55", "4", "110.0", "12.0", "5.0", "0.40", "30.0", "1.2", "0.15", "0.30" }, 'R'},
	{{ "5500.0", "2.6", "11.0", "3.3", "0.0", "0.5", "-0.20", "90", "0.70", "0.80", "0.50", "4", "120.0", "13.0", "6.0", "0.40", "25.0", "1.0", "0.15", "0.25" }, 'R'},
	{{ "25000.0", "3.3", "8.2", "2.5", "0.0", "0.0", "-0.70", "95", "1.00", "0.80", "0.50", "4", "75.0", "8.0", "4.0", "0.50", "25.0", "3.0", "0.20", "0.20" }, '4'},
	{{ "800.0", "1.6", "3.6", "1.3", "0.0", "0.0", "-0.10", "70", "0.80", "0.85", "0.50", "4", "150.0", "30.0", "9.0", "0.55", "35.0", "2.4", "0.10", "0.80" }, 'F'},
};
enum { NCARS = sizeof(cars) / sizeof(cars[0]) };

static void Load(tHandlingData &h, const Car &c, int id)
{
	memset(&h, 0, sizeof(h));
	h.nIdentifier = (tVehicleType)id;
	h.fMass = MassFromKg(ReadReal(c.f[0]));
	h.Dimension = CVector(ReadReal(c.f[1]), ReadReal(c.f[2]), ReadReal(c.f[3]));
	h.CentreOfMass = CVector(ReadReal(c.f[4]), ReadReal(c.f[5]), ReadReal(c.f[6]));
	h.nPercentSubmerged = atoi(c.f[7]);
	h.fTractionMultiplier = ReadReal(c.f[8]);
	h.fTractionLoss = ReadReal(c.f[9]);
	h.fTractionBias = ReadReal(c.f[10]);
	h.Transmission.nNumberOfGears = atoi(c.f[11]);
	h.Transmission.fMaxVelocity = ReadReal(c.f[12]);
	h.Transmission.fEngineAcceleration = ReadReal(c.f[13]) * 0.4f;
	h.Transmission.nDriveType = c.drive;
	h.fBrakeDeceleration = ReadReal(c.f[14]);
	h.fBrakeBias = ReadReal(c.f[15]);
	h.fSteeringLock = ReadReal(c.f[16]);
	h.fSuspensionForceLevel = ReadReal(c.f[17]);
	h.fSuspensionDampingLevel = ReadReal(c.f[18]);
	h.fCollisionDamageMultiplier = ReadReal(c.f[19]);
	mod_HandlingManager.ConvertDataToGameUnits(&h);
}

alignas(16) static unsigned char g_buf[sizeof(CVehicle) + 64];
static CVehicle *MakeCar(tHandlingData &h)
{
	memset(g_buf, 0, sizeof(g_buf));
	CVehicle *v = (CVehicle*)g_buf;
	v->SetType(ENTITY_TYPE_VEHICLE);
	v->GetMatrix().SetUnity();
	v->m_fMass = h.fMass;
	v->m_fTurnMass = h.fTurnMass;
	v->m_fElasticity = 0.05f;
	v->m_vecCentreOfMass = h.CentreOfMass;
	v->m_fAirResistance = h.Dimension.x*h.Dimension.z/h.fMass/MASS_UNIT_KG;
	v->m_modelIndex = 0;
	v->pHandling = &h;
	return v;
}

// one frame of the wheel section of CAutomobile::ProcessControl on flat ground
// straight == true keeps the body from yawing: without suspension and the
// rest of ProcessControl this stripped-down car is not yaw-stable, and a
// spin amplifies any difference into a different trajectory.
static void Frame(CVehicle *v, tHandlingData &h, Real gas, Real brakePedal, Real steer, uint8 &gear, Real &gearTime, Real limit, bool straight = true)
{
	v->m_fGasPedal = gas;
	Real fwdSpeed = DotProduct(v->m_vecMoveSpeed, v->GetForward());
	Real acceleration = h.Transmission.CalculateDriveAcceleration(gas, gear, gearTime, fwdSpeed, false);
	Real brake = brakePedal * h.fBrakeDeceleration * CTimer::GetTimeStep();
	Real traction = 0.004f * h.fTractionMultiplier / 4.0f;
	Real biasF = Real(2.0f)*h.fTractionBias, biasR = Real(2.0f) - biasF;
	Real bbF = Real(2.0f)*h.fBrakeBias, bbR = Real(2.0f)*(1.0f - h.fBrakeBias);
	Real hx = h.Dimension.x * 0.4f, hy = h.Dimension.y * 0.35f;
	for(int w = 0; w < 4; w++) {
		bool front = w < 2;
		CVector cp(w & 1 ? hx : -hx, front ? hy : -hy, Real(-0.6f));
		cp = Multiply3x3(v->GetMatrix(), cp);
		CVector fwd = v->GetForward(), right = v->GetRight();
		if(front) {
			Real s = Sin(steer), c = Cos(steer);
			fwd = Multiply3x3(v->GetMatrix(), CVector(-s, c, 0.0f));
			right = Multiply3x3(v->GetMatrix(), CVector(c, s, 0.0f));
		}
		CVector cs = v->GetSpeed(cp);
		bool driven = front ? h.Transmission.nDriveType != 'R' : h.Transmission.nDriveType != 'F';
		Real ws = 0; tWheelState st = WHEEL_STATE_NORMAL;
		v->ProcessWheel(fwd, right, cs, cp, 4, driven ? acceleration : Real(0.0f), brake * (front ? bbF : bbR),
		                limit * traction * (front ? biasF : biasR), w, &ws, &st, WHEEL_STATUS_OK);
	}
	v->ApplyAirResistance();
	v->ApplyFriction();
	if(straight) { v->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f); v->m_vecMoveSpeed.x = 0.0f; }
	v->ApplyTurnSpeed();
	v->ApplyMoveSpeed();
	v->GetMatrix().Reorthogonalise();
}

int main()
{
	setvbuf(stdout, nullptr, _IONBF, 0);
	static tHandlingData hd[NCARS];
	for(int i = 0; i < NCARS; i++) {
		Load(hd[i], cars[i], i);
		tHandlingData &h = hd[i];
		printf("HD %d %.3f %.7f %.6f %.6f %.7f %.3f\n", i, Kg(h.fTurnMass), D(h.Transmission.fEngineAcceleration) / ENGINE_ACCEL_SCALE,
		       D(h.Transmission.fMaxVelocity), D(h.Transmission.fMaxCruiseVelocity), D(h.fBrakeDeceleration), Kg(h.fBuoyancy));
		for(int g = 0; g <= h.Transmission.nNumberOfGears; g++)
			printf("GR %d %.6f %.6f %.6f\n", i * 10 + g, D(h.Transmission.Gears[g].fMaxVelocity), D(h.Transmission.Gears[g].fShiftUpVelocity), D(h.Transmission.Gears[g].fShiftDownVelocity));
	}
	const double steps[] = { 1.0, 2.5 };
	for(int si = 0; si < 2; si++) {
		CTimer::SetTimeStep(steps[si] == 1.0 ? Real(1.0f) : Real(2.5f));
		int frames = si ? 160 : 400;
		for(int i = 0; i < NCARS; i++) {
			tHandlingData &h = hd[i];
			Real limit = 1.0f;
			// a) full throttle from rest, b) then coast, c) then brake
			CVehicle *v = MakeCar(h);
			uint8 gear = 1; Real gt = 0;
			for(int f = 0; f < frames; f++) {
				Frame(v, h, 1.0f, 0.0f, 0.0f, gear, gt, limit);
				if(f % (frames / 8) == 0) printf("AC %d %.6f %.6f %d\n", si * 10000 + i * 1000 + f, D(v->m_vecMoveSpeed.y), D(v->m_vecMoveSpeed.x), gear);
			}
			for(int f = 0; f < frames / 2; f++) Frame(v, h, 0.0f, 0.0f, 0.0f, gear, gt, limit);
			printf("CO %d %.6f %.6f\n", si * 100 + i, D(v->m_vecMoveSpeed.y), D(v->GetPosition().y));
			for(int f = 0; f < frames / 4; f++) Frame(v, h, 0.0f, 1.0f, 0.0f, gear, gt, limit);
			printf("BR %d %.6f %.6f\n", si * 100 + i, D(v->m_vecMoveSpeed.y), D(v->GetPosition().y));
			// d) cornering response: from a fixed state (speed 0.25 forward,
			// 0.04 sideways, some yaw), 12 frames with half steering lock
			v = MakeCar(h); gear = 2; gt = 0;
			v->m_vecMoveSpeed = CVector(Real(0.04f), Real(0.25f), Real(0.0f));
			v->m_vecTurnSpeed = CVector(Real(0.0f), Real(0.0f), Real(0.01f));
			Real lock = DEGTORAD(h.fSteeringLock) * 0.5f;
			for(int f = 0; f < 12; f++) Frame(v, h, 0.6f, 0.0f, lock, gear, gt, limit, false);
			printf("TU %d %.6f %.6f %.6f %.5f %.5f\n", si * 100 + i, D(v->m_vecMoveSpeed.x), D(v->m_vecMoveSpeed.y), D(v->m_vecTurnSpeed.z),
			       D(v->GetPosition().x), D(v->GetPosition().y));
		}
	}
	fprintf(stderr, "overflow traps: %d\n", g_traps);
	return 0;
}
