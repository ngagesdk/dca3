#pragma once

class CSprite2d
{
	static Real RecipNearClip;
	static int32 mCurrentBank;
	static RwTexture *mpBankTextures[10];
	static int32 mCurrentSprite[10];
	static int32 mBankStart[10];
	static RwIm2DVertex maBankVertices[500];
	static RwIm2DVertex maVertices[8];
public:
	RwTexture *m_pTexture;

	static void SetRecipNearClip(void);
	static void InitPerFrame(void);
	static int32 GetBank(int32 n, RwTexture *tex);
	static void AddSpriteToBank(int32 bank, const CRect &rect, const CRGBA &col,
		Real u0, Real v0, Real u1, Real v1, Real u3, Real v3, Real u2, Real v2);
	static void DrawBank(int32 bank);

	CSprite2d(void) : m_pTexture(nil) {};
	~CSprite2d(void) { Delete(); };
	void Delete(void);
	void SetRenderState(void);
	void SetTexture(const char *name);
	void SetTexture(const char *name, const char *mask);
	void SetAddressing(RwTextureAddressMode addr);
	void Draw(Real x, Real y, Real w, Real h, const CRGBA &col);
	void Draw(const CRect &rect, const CRGBA &col);
	void Draw(const CRect &rect, const CRGBA &col,
		Real u0, Real v0, Real u1, Real v1, Real u3, Real v3, Real u2, Real v2);
	void Draw(const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
	void Draw(Real x1, Real y1, Real x2, Real y2, Real x3, Real y3, Real x4, Real y4, const CRGBA &col);

	static void SetVertices(const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3, uint32 far);
	static void SetVertices(const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3,
		Real u0, Real v0, Real u1, Real v1, Real u3, Real v3, Real u2, Real v2);
	static void SetVertices(Real x1, Real y1, Real x2, Real y2, Real x3, Real y3, Real x4, Real y4,
		const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
	static void SetVertices(int n, Real *positions, Real *uvs, const CRGBA &col);
	static void SetMaskVertices(int n, Real *positions);
	static void SetVertices(RwIm2DVertex *verts, const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3,
		Real u0, Real v0, Real u1, Real v1, Real u3, Real v3, Real u2, Real v2);

	static void DrawRect(const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3, bool far=false);
	static void DrawRect(const CRect &r, const CRGBA &col);
	static void DrawRectXLU(const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3, bool far=false);

	static void Draw2DPolygon(Real x1, Real y1, Real x2, Real y2, Real x3, Real y3, Real x4, Real y4, const CRGBA &color);

	static RwIm2DVertex* GetVertices() { return maVertices; };
};
