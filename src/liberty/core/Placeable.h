#pragma once

class CPlaceable
{
protected:
	CMatrix m_matrix;

public:
	// disable allocation
	static void *operator new(size_t) throw();

	CPlaceable(void);
	virtual ~CPlaceable(void);
	const CVector &GetPosition(void) { return m_matrix.GetPosition(); }
	void SetPosition(Real x, Real y, Real z) {
		m_matrix.GetPosition().x = x;
		m_matrix.GetPosition().y = y;
		m_matrix.GetPosition().z = z;
	}
	void SetPosition(const CVector &pos) { m_matrix.GetPosition() = pos; }
	CVector &GetRight(void) { return m_matrix.GetRight(); }
	CVector &GetForward(void) { return m_matrix.GetForward(); }
	CVector &GetUp(void) { return m_matrix.GetUp(); }
	CMatrix &GetMatrix(void) { return m_matrix; }
	void SetMatrix(CMatrix &newMatrix) { m_matrix = newMatrix; }
	void SetTransform(RwMatrix *m) { m_matrix = CMatrix(m, false); }
	void SetHeading(Real angle);
	void SetOrientation(Real x, Real y, Real z){
		CVector pos = m_matrix.GetPosition();
		m_matrix.SetRotate(x, y, z);
		m_matrix.Translate(pos);
	}
	bool IsWithinArea(Real x1, Real y1, Real x2, Real y2);
	bool IsWithinArea(Real x1, Real y1, Real z1, Real x2, Real y2, Real z2);
};

VALIDATE_SIZE(CPlaceable, 0x4C);
