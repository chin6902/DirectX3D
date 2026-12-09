/*============================================================================
Contents   :  [texture.h]

Author     : Chin Qing You
LastUpdate : 2026/12/08
-----------------------------------------------------------------------------
TextureManager
============================================================================*/
#ifndef TEXTURE_H 
#define TEXTURE_H

#include <d3d11.h>
#include <DirectXMath.h>
#include <string>

constexpr int TEXTURE_INVALID_ID = -1;

void Texture_Initialize();
void Texture_Finalize();

// 成功するたびに ref_count +1 → 同じ回数 Release すること
int Texture_Load(const wchar_t* pFileName, bool bMipMap = true);
int Texture_Load(const std::string& label, const wchar_t* pFileName, bool bMipMap = true);
int Texture_Register(ID3D11ShaderResourceView* srv);
int Texture_Register(const std::string& label, ID3D11ShaderResourceView* srv);
//(register to render target) cant set target view and shader resource view to the same texture at the same time

// 参照カウントは増えない
int  Texture_GetID(const std::string& label);
bool Texture_IsValid(int texture_id);

void Texture_Release(int& texture_id); 
void Texture_Release(const int* pTextureIDs, int count);
void Texture_Release(const std::string& label);
void Texture_AllRelease();

void Texture_SetTexture(int texture_id, UINT slot = 0);
void Texture_SetTexture(const std::string& label, UINT slot = 0);
ID3D11ShaderResourceView* Texture_GetSRV(int texture_id);

DirectX::XMUINT2 Texture_GetSize(int texture_id);
unsigned int Texture_GetWidth(int texture_id);
unsigned int Texture_GetHeight(int texture_id);

DirectX::XMUINT2 Texture_GetSize(const std::string& label);
unsigned int Texture_GetWidth(const std::string& label);
unsigned int Texture_GetHeight(const std::string& label);

#endif