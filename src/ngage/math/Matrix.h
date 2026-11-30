// Matrix.h (N-Gage) - fixed-point CMatrix, same interface and field layout
// (16 Reals: right, forward, up, position rows) as the original.
#pragma once
#include "Vector.h"

class alignas(8) CMatrix
{
public:
	// Plain members (no anonymous-struct union): Real has constructors.
	// F(row, col) replaces the original f[row][col] view.
	Real rx, ry, rz, rw;
	Real fx, fy, fz, fw;
	Real ux, uy, uz, uw;
	Real px, py, pz, pw;
	Real &F(int r, int c) { return (&rx)[r * 4 + c]; }
	const Real &F(int r, int c) const { return (&rx)[r * 4 + c]; }
	RwMatrix *m_attachment;
	bool m_hasRwMatrix;   // are we the owner?

	CMatrix(void) : m_attachment(nullptr), m_hasRwMatrix(false) { rw = fw = uw = 0; pw = 1; }
	CMatrix(CMatrix const &m);
	CMatrix(RwMatrix *matrix, bool owner = false);
	CMatrix(Real scale) : m_attachment(nullptr), m_hasRwMatrix(false) { SetScale(scale); }
	~CMatrix(void);

	void Attach(RwMatrix *matrix, bool owner = false);
	void AttachRW(RwMatrix *matrix, bool owner = false);
	void Detach(void);
	void Update(void);
	void UpdateRW(void);
	void operator=(CMatrix const &rhs);
	CMatrix &operator+=(CMatrix const &rhs);
	CMatrix &operator*=(CMatrix const &rhs);

	CVector &GetPosition(void) { return *(CVector*)&px; }
	CVector &GetRight(void)    { return *(CVector*)&rx; }
	CVector &GetForward(void)  { return *(CVector*)&fx; }
	CVector &GetUp(void)       { return *(CVector*)&ux; }
	const CVector &GetPosition(void) const { return *(const CVector*)&px; }
	const CVector &GetRight(void) const    { return *(const CVector*)&rx; }
	const CVector &GetForward(void) const  { return *(const CVector*)&fx; }
	const CVector &GetUp(void) const       { return *(const CVector*)&ux; }

	void SetTranslate(Real x, Real y, Real z);
	void SetTranslate(const CVector &t) { SetTranslate(t.x, t.y, t.z); }
	void Translate(Real x, Real y, Real z) { px += x; py += y; pz += z; }
	void Translate(const CVector &t) { Translate(t.x, t.y, t.z); }
	void SetScale(Real s);
	void Scale(Real s) { for(int i = 0; i < 3; i++) for(int j = 0; j < 3; j++) F(i, j) *= s; }
	void SetRotateXOnly(Real a);
	void SetRotateYOnly(Real a);
	void SetRotateZOnly(Real a);
	void SetRotateX(Real a) { SetRotateXOnly(a); px = py = pz = 0; }
	void SetRotateY(Real a) { SetRotateYOnly(a); px = py = pz = 0; }
	void SetRotateZ(Real a) { SetRotateZOnly(a); px = py = pz = 0; }
	void SetRotate(Real xa, Real ya, Real za);
	void Rotate(Real x, Real y, Real z);
	void RotateX(Real a);
	void RotateY(Real a);
	void RotateZ(Real a);
	void Reorthogonalise(void);
	void CopyOnlyMatrix(const CMatrix &o);
	void SetUnity(void);
	void ResetOrientation(void);
	void SetTranslateOnly(Real x, Real y, Real z) { px = x; py = y; pz = z; }
	void SetTranslateOnly(const CVector &p) { SetTranslateOnly(p.x, p.y, p.z); }
	void CheckIntegrity() {}
};

CMatrix &Invert(const CMatrix &src, CMatrix &dst);
CMatrix Invert(const CMatrix &m);
CMatrix operator*(const CMatrix &a, const CMatrix &b);

inline CVector MultiplyInverse(const CMatrix &m, const CVector &v)
{
	CVector d(v.x - m.px, v.y - m.py, v.z - m.pz);
	return CVector(fx::Dot3(m.rx, d.x, m.ry, d.y, m.rz, d.z),
	               fx::Dot3(m.fx, d.x, m.fy, d.y, m.fz, d.z),
	               fx::Dot3(m.ux, d.x, m.uy, d.y, m.uz, d.z));
}

// Same storage as the original: position + two int8 axes (right, up)
class CCompressedMatrixNotAligned
{
	CVector m_vecPos;
	fx::int8 m_rightX, m_rightY, m_rightZ;
	fx::int8 m_upX, m_upY, m_upZ;
public:
	void CompressFromFullMatrix(CMatrix &m);
	void DecompressIntoFullMatrix(CMatrix &m);
};
class CCompressedMatrix : public CCompressedMatrixNotAligned { int _alignment; };
