// Rect.h (N-Gage) - fixed-point CRect. Empty rect uses +-kMax sentinels.
#pragma once
#include "Vector2D.h"
class CRect
{
public:
	Real left, bottom, right, top;   // same member order as the original
	CRect(void) : left(fx::kMax), bottom(fx::kMin), right(fx::kMin), top(fx::kMax) {}
	CRect(Real l, Real t, Real r, Real b) : left(l), bottom(b), right(r), top(t) {}
	void ContainPoint(CVector const &v) {
		if(v.x < left) left = v.x;
		if(v.x > right) right = v.x;
		if(v.y < top) top = v.y;
		if(v.y > bottom) bottom = v.y;
	}
	void ContainRect(const CRect &r) {
		if(r.left < left) left = r.left;
		if(r.right > right) right = r.right;
		if(r.top < top) top = r.top;
		if(r.bottom > bottom) bottom = r.bottom;
	}
	bool IsPointInside(const CVector2D &p) const { return p.x >= left && p.x <= right && p.y >= top && p.y <= bottom; }
	bool IsPointInside(const CVector2D &p, Real e) const {
		return p.x >= left - e && p.x <= right + e && p.y >= top - e && p.y <= bottom + e;
	}
	void Translate(Real x, Real y) { left += x; right += x; bottom += y; top += y; }
	void Grow(Real r) { left -= r; right += r; top -= r; bottom += r; }
	void Grow(Real l, Real r) { left -= l; top -= l; right += r; bottom += r; }
	void Grow(Real l, Real r, Real t, Real b) { left -= l; top -= t; right += r; bottom += b; }
	Real GetWidth(void) const { return right - left; }
	Real GetHeight(void) const { return bottom - top; }
};
