// CPhysical force/collision/friction/drag code, built twice from the same
// engine sources: fixed point (GTA_NGAGE, 16 kg mass unit) and float (kg).
// Both print the same deterministic cases in kg and units/frame;
// compare_physics.py compares them. Run: tests/ngage/run_physics_test.sh
// Objects are raw zeroed memory with the fields the code reads set by hand:
// the entity constructors live in files this test does not link.
#include "common.h"
#include "Physical.h"
#include "Timer.h"
#include "World.h"
#include "SurfaceTable.h"
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <new>
#include <cstdlib>
#undef printf

#ifdef GTA_NGAGE
static int g_traps = 0;
#include <execinfo.h>
void fx::OverflowTrap(const char *w) {
	if(g_traps++ < 3) {
		fprintf(stderr, "overflow trap: %s\n", w);
		if(getenv("TRAP_BT")) { void *bt[8]; int n = backtrace(bt, 8); backtrace_symbols_fd(bt, n, 2); }
	}
}
static Real R(double d) { return Real::FromRaw((fx::int32)llround(d * 65536.0)); }
static double D(Real r) { return r.raw / 65536.0; }
#else
static int g_traps = 0;
static Real R(double d) { return (float)d; }
static double D(Real r) { return r; }
#endif
static Real M(double kg) { return R(kg / MASS_UNIT_KG); }          // mass/impulse in engine units
static double Kg(Real m) { return D(m) * MASS_UNIT_KG; }
static uint32_t g_seed = 13579u;
static double rnd(double a, double b) { g_seed = g_seed * 1664525u + 1013904223u; return a + (b - a) * ((g_seed >> 8) / 16777216.0); }
static double q(double d) { return llround(d * 65536.0) / 65536.0; }
static CVector V(double x, double y, double z) { return CVector(R(q(x)), R(q(y)), R(q(z))); }

// engine statics the code under test reads (their own .cpp files are not linked)
Real CTimer::ms_fTimeStep;
bool CWorld::bNoMoreCollisionTorque;

alignas(16) static unsigned char g_buf[4][sizeof(CPhysical) + 64];
static CPhysical *Make(int slot, int type, double kg, double turnkg, CVector pos)
{
	memset(g_buf[slot], 0, sizeof(g_buf[slot]));
	CPhysical *p = (CPhysical*)g_buf[slot];
	p->SetType(type);
	p->GetMatrix().SetUnity();
	p->GetMatrix().GetPosition() = pos;
	p->m_fMass = M(kg);
	p->m_fTurnMass = M(turnkg);
	p->m_fElasticity = R(0.1);
	p->m_vecCentreOfMass = CVector(0, 0, 0);
	return p;
}
static void Out(const char *tag, int i, CPhysical *p)
{
	printf("%s %d %.6f %.6f %.6f %.6f %.6f %.6f\n", tag, i, D(p->m_vecMoveSpeed.x), D(p->m_vecMoveSpeed.y), D(p->m_vecMoveSpeed.z),
	       D(p->m_vecTurnSpeed.x), D(p->m_vecTurnSpeed.y), D(p->m_vecTurnSpeed.z));
}
// turn mass the way HandlingMgr derives it: (w^2 + l^2) * m / 12
static double TurnKg(double kg, double w, double l) { return (w * w + l * l) * kg / 12; }

int main()
{
	setvbuf(stdout, nullptr, _IONBF, 0);
	CTimer::SetTimeStep(1.0f);
	// vehicle masses from GTA III's handling.cfg range (kg) and sizes (units)
	const double cars[][3] = { {1200, 1.9, 4.4}, {1700, 2.2, 5.0}, {3800, 2.6, 7.5}, {5500, 2.6, 11}, {25000, 3.3, 8.2} };
	for(int i = 0; i < 3000; i++) {
		const double *a = cars[i % 5], *b = cars[(i / 5) % 5];
		CPhysical *A = Make(0, ENTITY_TYPE_VEHICLE, a[0], TurnKg(a[0], a[1], a[2]), V(rnd(-1000, 1000), rnd(-1000, 1000), rnd(0, 20)));
		CPhysical *B = Make(1, ENTITY_TYPE_VEHICLE, b[0], TurnKg(b[0], b[1], b[2]), A->GetPosition() + V(rnd(-4, 4), rnd(-4, 4), rnd(-0.5, 0.5)));
		A->m_vecMoveSpeed = V(rnd(-1, 1), rnd(-1, 1), rnd(-0.1, 0.1));
		B->m_vecMoveSpeed = V(rnd(-1, 1), rnd(-1, 1), rnd(-0.1, 0.1));
		A->m_vecTurnSpeed = V(rnd(-0.02, 0.02), rnd(-0.02, 0.02), rnd(-0.05, 0.05));
		B->m_vecTurnSpeed = V(rnd(-0.02, 0.02), rnd(-0.02, 0.02), rnd(-0.05, 0.05));
		A->m_vecCentreOfMass = V(rnd(-0.3, 0.3), rnd(-0.3, 0.3), rnd(-0.3, 0));
		CColPoint cp;
		CVector n = V(rnd(-1, 1), rnd(-1, 1), rnd(-0.5, 0.5)); n.Normalise();
		cp.normal = n;
		cp.point = (A->GetPosition() + B->GetPosition()) / 2.0f;
		Real ia = R(-1), ib = R(-1);
		if(i == 1860 && getenv("DBG")) { Out("pre", i, A); fprintf(stderr, "n %.6f %.6f %.6f p %.5f %.5f %.5f elast %.5f heavy %d hitwall %d\n", D(cp.normal.x), D(cp.normal.y), D(cp.normal.z), D(cp.point.x - A->GetPosition().x), D(cp.point.y - A->GetPosition().y), D(cp.point.z - A->GetPosition().z), D(A->m_fElasticity), A->bIsHeavy, A->bHasHitWall); }
		bool hit = A->ApplyCollision(B, cp, ia, ib);
		printf("VV %d %d %.4f %.4f\n", i, hit, Kg(ia), Kg(ib));
		Out("VA", i, A); Out("VB", i, B);
	}
	// ped (ped physics) against vehicles
	for(int i = 0; i < 1000; i++) {
		const double *b = cars[i % 5];
		// typed as an object with ped physics: the CPed-only branches call Ped.cpp
		CPhysical *A = Make(0, ENTITY_TYPE_OBJECT, 70, 100, V(rnd(-500, 500), rnd(-500, 500), rnd(0, 10)));
		A->bPedPhysics = true;
		CPhysical *B = Make(1, ENTITY_TYPE_VEHICLE, b[0], TurnKg(b[0], b[1], b[2]), A->GetPosition() + V(rnd(-2, 2), rnd(-2, 2), 0));
		A->m_vecMoveSpeed = V(rnd(-0.15, 0.15), rnd(-0.15, 0.15), 0);
		B->m_vecMoveSpeed = V(rnd(-1, 1), rnd(-1, 1), 0);
		CColPoint cp; CVector n = V(rnd(-1, 1), rnd(-1, 1), rnd(-0.2, 0.2)); n.Normalise(); cp.normal = n;
		cp.point = A->GetPosition();
		Real ia = R(-1), ib = R(-1);
		bool hit = A->ApplyCollision(B, cp, ia, ib);
		printf("PV %d %d %.4f %.4f\n", i, hit, Kg(ia), Kg(ib));
		Out("PA", i, A); Out("PB", i, B);
	}
	// single forces and torques
	for(int i = 0; i < 2000; i++) {
		const double *a = cars[i % 5];
		CPhysical *A = Make(0, ENTITY_TYPE_VEHICLE, a[0], TurnKg(a[0], a[1], a[2]), V(rnd(-1000, 1000), rnd(-1000, 1000), rnd(0, 20)));
		A->m_vecCentreOfMass = V(rnd(-0.3, 0.3), rnd(-0.3, 0.3), rnd(-0.3, 0));
		CVector f = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * M(a[0] * rnd(0, 1.5)), r = V(rnd(-1.5, 1.5), rnd(-4, 4), rnd(-1, 1));
		A->ApplyMoveForce(f);
		A->ApplyTurnForce(f, r);
		Out("TF", i, A);
	}
	// effective mass at a point (heavy vehicles: 1/m is coarse in Q16.16)
	for(int i = 0; i < 1000; i++) {
		const double *a = cars[i % 5];
		CPhysical *A = Make(0, ENTITY_TYPE_VEHICLE, a[0], TurnKg(a[0], a[1], a[2]), V(0, 0, 0));
		CVector pos = V(rnd(-3, 3), rnd(-5, 5), rnd(-1, 1)), dir = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); dir.Normalise();
		printf("GM %d %.4f %.4f\n", i, Kg(A->GetMass(pos, dir)), Kg(A->GetMassTweak(pos, dir, R(2.0))));
	}
	// the rest at the N-Gage's expected ~20 fps: time step 2.5 (50 fps = 1)
	CTimer::SetTimeStep(2.5f);
	// friction against the ground: 50 frames of ApplyFriction(adhesion) + ApplyFriction()
	for(int i = 0; i < 300; i++) {
		const double *a = cars[i % 5];
		CPhysical *A = Make(0, ENTITY_TYPE_VEHICLE, a[0], TurnKg(a[0], a[1], a[2]), V(rnd(-1000, 1000), rnd(-1000, 1000), 0));
		A->m_vecMoveSpeed = V(rnd(-1, 1), rnd(-1, 1), 0);
		A->m_vecTurnSpeed = V(0, 0, rnd(-0.05, 0.05));
		for(int f = 0; f < 50; f++) {
			CColPoint cp; cp.normal = CVector(0, 0, 1); cp.surfaceA = 0; cp.surfaceB = SURFACE_GRASS;	// grass: no spark particles
			cp.point = A->GetPosition() + V(rnd(-1, 1), rnd(-2, 2), -0.5);
			A->ApplyFriction(R(q(a[0] * 0.02 / 4 / 50)), cp);   // surface.dat-style limit: stays in its own (kg-based) units
			A->ApplyFriction();
		}
		Out("FR", i, A);
	}
	// air resistance: 200 frames, car drag (k = area/kg) and per-frame factors
	for(int i = 0; i < 200; i++) {
		const double *a = cars[i % 5];
		CPhysical *A = Make(0, ENTITY_TYPE_VEHICLE, a[0], TurnKg(a[0], a[1], a[2]), V(0, 0, 0));
		A->m_fAirResistance = (i % 2) ? R(q(a[1] * 1.5 / a[0])) : R(q(rnd(0.97, 0.999)));
		A->m_vecMoveSpeed = V(rnd(-1.5, 1.5), rnd(-1.5, 1.5), 0);
		A->m_vecTurnSpeed = V(0, 0, rnd(-0.05, 0.05));
		for(int f = 0; f < 200; f++) { A->ApplyAirResistance(); if(i == 1 && f < 2 && getenv("DBG")) { Real drag = (Real)(A->m_fAirResistance*0.5f*A->m_vecMoveSpeed.MagnitudeSqr()); Real ff = Pow(1.0f/Abs(drag + 1.0f), CTimer::GetTimeStep()); fprintf(stderr, "AR1 f%d k=%.6f v=%.6f drag=%.6f f=%.6f ts=%.3f\n", f, D(A->m_fAirResistance), D(A->m_vecMoveSpeed.x), D(drag), D(ff), D(CTimer::GetTimeStep())); } }
		Out("AR", i, A);
	}
	// suspension-like springs: ApplySpringCollision + ApplySpringDampening, 100 frames
	for(int i = 0; i < 300; i++) {
		const double *a = cars[i % 5];
		CPhysical *A = Make(0, ENTITY_TYPE_VEHICLE, a[0], TurnKg(a[0], a[1], a[2]), V(0, 0, 0));
		A->m_vecMoveSpeed = V(rnd(-0.1, 0.1), rnd(-0.1, 0.1), rnd(-0.1, 0.1));
		for(int f = 0; f < 100; f++) {
			CVector dir(0, 0, -1), pt = V(((f & 1) ? 1 : -1) * a[1] / 2, ((f & 2) ? 1 : -1) * a[2] / 3, -0.3), spd = A->GetSpeed(pt);
			A->ApplySpringCollision(R(q(0.12)), dir, pt, R(q(rnd(0.4, 1.0))), R(1.0));
			A->ApplySpringDampening(R(q(0.13)), dir, pt, spd);
		}
		Out("SP", i, A);
	}
	fprintf(stderr, "overflow traps: %d\n", g_traps);
	return 0;
}
