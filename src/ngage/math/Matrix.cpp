// Matrix.cpp (N-Gage) - fixed-point implementation. Orientation rows are
// unit vectors, so every product of two components stays inside Q16.16.
#include "Matrix.h"

CMatrix::CMatrix(CMatrix const &m) : m_attachment(nullptr), m_hasRwMatrix(false) { *this = m; }
CMatrix::CMatrix(RwMatrix *matrix, bool owner) : m_attachment(nullptr), m_hasRwMatrix(false) { Attach(matrix, owner); }
CMatrix::~CMatrix(void) { if(m_hasRwMatrix && m_attachment) RwMatrixDestroy(m_attachment); }

void CMatrix::Attach(RwMatrix *matrix, bool owner)
{
	if(m_attachment && m_hasRwMatrix) RwMatrixDestroy(m_attachment);
	m_attachment = matrix;
	m_hasRwMatrix = owner;
	Update();
}
void CMatrix::AttachRW(RwMatrix *matrix, bool owner)
{
	if(m_hasRwMatrix && m_attachment) RwMatrixDestroy(m_attachment);
	m_attachment = matrix;
	m_hasRwMatrix = owner;
	UpdateRW();
}
void CMatrix::Detach(void)
{
	if(m_hasRwMatrix && m_attachment) RwMatrixDestroy(m_attachment);
	m_attachment = nullptr;
}
void CMatrix::Update(void)
{
	if(!m_attachment) return;
	GetRight()    = m_attachment->right;
	GetForward()  = m_attachment->up;
	GetUp()       = m_attachment->at;
	GetPosition() = m_attachment->pos;
}
void CMatrix::UpdateRW(void)
{
	if(!m_attachment) return;
	m_attachment->right = GetRight();
	m_attachment->up    = GetForward();
	m_attachment->at    = GetUp();
	m_attachment->pos   = GetPosition();
	RwMatrixUpdate(m_attachment);
}
void CMatrix::operator=(CMatrix const &rhs)
{
	CopyOnlyMatrix(rhs);
	if(m_attachment) UpdateRW();
}
void CMatrix::CopyOnlyMatrix(const CMatrix &o)
{
	for(int i = 0; i < 4; i++) for(int j = 0; j < 4; j++) F(i, j) = o.F(i, j);
}
CMatrix &CMatrix::operator+=(CMatrix const &rhs)
{
	for(int i = 0; i < 4; i++) for(int j = 0; j < 3; j++) F(i, j) += rhs.F(i, j);
	return *this;
}
void CMatrix::SetUnity(void)
{
	rx = 1; ry = 0; rz = 0;
	fx = 0; fy = 1; fz = 0;
	ux = 0; uy = 0; uz = 1;
	px = 0; py = 0; pz = 0;
}
void CMatrix::ResetOrientation(void)
{
	rx = 1; ry = 0; rz = 0;
	fx = 0; fy = 1; fz = 0;
	ux = 0; uy = 0; uz = 1;
}
void CMatrix::SetScale(Real s)
{
	SetUnity();
	rx = s; fy = s; uz = s;
}
void CMatrix::SetTranslate(Real x, Real y, Real z)
{
	ResetOrientation();
	px = x; py = y; pz = z;
}
void CMatrix::SetRotateXOnly(Real a)
{
	fx::SinCosPair sc = SinCos(a);
	rx = 1; ry = 0;         rz = 0;
	fx = 0; fy = sc.second; fz = sc.first;
	ux = 0; uy = -sc.first; uz = sc.second;
}
void CMatrix::SetRotateYOnly(Real a)
{
	fx::SinCosPair sc = SinCos(a);
	rx = sc.second; ry = 0; rz = -sc.first;
	fx = 0;         fy = 1; fz = 0;
	ux = sc.first;  uy = 0; uz = sc.second;
}
void CMatrix::SetRotateZOnly(Real a)
{
	fx::SinCosPair sc = SinCos(a);
	rx = sc.second;  ry = sc.first;  rz = 0;
	fx = -sc.first;  fy = sc.second; fz = 0;
	ux = 0;          uy = 0;         uz = 1;
}
// Same convention as the engine: rotation applied X, then Y, then Z.
void CMatrix::SetRotate(Real xa, Real ya, Real za)
{
	fx::SinCosPair X = SinCos(xa), Y = SinCos(ya), Z = SinCos(za);
	Real sX = X.first, cX = X.second, sY = Y.first, cY = Y.second, sZ = Z.first, cZ = Z.second;
	rx = cZ * cY - (sZ * sX) * sY;  ry = (cZ * sX) * sY + sZ * cY;  rz = -cX * sY;
	fx = -sZ * cX;                  fy = cZ * cX;                   fz = sX;
	ux = (sZ * sX) * cY + cZ * sY;  uy = sZ * sY - (cZ * sX) * cY;  uz = cX * cY;
	px = 0; py = 0; pz = 0;
}
// Pre-multiply every row (incl. position) by an axis rotation.
static inline void RotRows(CMatrix &m, int a, int b, Real s, Real c)
{
	for(int i = 0; i < 4; i++) {
		Real p = m.F(i, a), q = m.F(i, b);
		m.F(i, a) = c * p - s * q;
		m.F(i, b) = c * q + s * p;
	}
}
void CMatrix::RotateX(Real x) { fx::SinCosPair sc = SinCos(x); RotRows(*this, 1, 2, sc.first, sc.second); }
void CMatrix::RotateY(Real y) { fx::SinCosPair sc = SinCos(y); RotRows(*this, 2, 0, sc.first, sc.second); }
void CMatrix::RotateZ(Real z) { fx::SinCosPair sc = SinCos(z); RotRows(*this, 0, 1, sc.first, sc.second); }
void CMatrix::Rotate(Real x, Real y, Real z)
{
	CMatrix r;
	r.SetRotate(x, y, z);
	*this = r * *this;
}
CMatrix &CMatrix::operator*=(CMatrix const &rhs)
{
	*this = *this * rhs;
	return *this;
}
void CMatrix::Reorthogonalise(void)
{
	CVector &r = GetRight(), &fw = GetForward(), &up = GetUp();
	up = CrossProduct(r, fw);
	up.Normalise();
	r = CrossProduct(fw, up);
	r.Normalise();
	fw = CrossProduct(up, r);
}

// m1 * m2 with GTA's row layout: result row i = m1 applied to m2's row i.
CMatrix operator*(const CMatrix &m1, const CMatrix &m2)
{
	CMatrix out;
	for(int i = 0; i < 4; i++) {
		for(int j = 0; j < 3; j++) {
			Real v = fx::Dot3(m1.F(0, j), m2.F(i, 0), m1.F(1, j), m2.F(i, 1), m1.F(2, j), m2.F(i, 2));
			out.F(i, j) = (i == 3) ? v + m1.F(3, j) : v;
		}
	}
	return out;
}

// General affine inverse (handles scaled matrices). det is accumulated in
// 64 bits; cofactors of unit-scale rows stay in Q16.16.
CMatrix &Invert(const CMatrix &s, CMatrix &d)
{
	Real c00 = s.fy * s.uz - s.fz * s.uy, c01 = s.fz * s.ux - s.fx * s.uz, c02 = s.fx * s.uy - s.fy * s.ux;
	Wide det = fx::MulWide(s.rx, c00) + fx::MulWide(s.ry, c01) + fx::MulWide(s.rz, c02);
	Real inv = fx::kOne / Real(det);
	CMatrix t;
	t.rx = c00 * inv;
	t.ry = (s.uy * s.rz - s.uz * s.ry) * inv;
	t.rz = (s.ry * s.fz - s.rz * s.fy) * inv;
	t.fx = c01 * inv;
	t.fy = (s.uz * s.rx - s.ux * s.rz) * inv;
	t.fz = (s.rz * s.fx - s.rx * s.fz) * inv;
	t.ux = c02 * inv;
	t.uy = (s.ux * s.ry - s.uy * s.rx) * inv;
	t.uz = (s.rx * s.fy - s.ry * s.fx) * inv;
	t.px = -(s.px * t.rx + s.py * t.fx + s.pz * t.ux);
	t.py = -(s.px * t.ry + s.py * t.fy + s.pz * t.uy);
	t.pz = -(s.px * t.rz + s.py * t.fz + s.pz * t.uz);
	d.CopyOnlyMatrix(t);
	d.rw = d.fw = d.uw = 0; d.pw = 1;
	return d;
}
CMatrix Invert(const CMatrix &m) { CMatrix d; return Invert(m, d); }

// int8 axes in units of 1/127, as in the original save format
static inline fx::int8 PackUnit(Real v) { return (fx::int8)fx::Clamp(v * 127, -127, 127).Round(); }
void CCompressedMatrixNotAligned::CompressFromFullMatrix(CMatrix &m)
{
	m_vecPos = m.GetPosition();
	m_rightX = PackUnit(m.rx); m_rightY = PackUnit(m.ry); m_rightZ = PackUnit(m.rz);
	m_upX = PackUnit(m.fx);    m_upY = PackUnit(m.fy);    m_upZ = PackUnit(m.fz);
}
void CCompressedMatrixNotAligned::DecompressIntoFullMatrix(CMatrix &m)
{
	m.GetRight() = CVector(m_rightX, m_rightY, m_rightZ) / Real(127);
	m.GetForward() = CVector(m_upX, m_upY, m_upZ) / Real(127);
	m.GetRight().Normalise();
	m.GetForward().Normalise();
	m.GetUp() = CrossProduct(m.GetRight(), m.GetForward());
	m.GetPosition() = m_vecPos;
	m.Reorthogonalise();
}
