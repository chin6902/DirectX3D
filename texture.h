/*============================================================================
Contents   :  [texture.h]
              
Author     : Chin Qing You
LastUpdate : 2026/06/10
-----------------------------------------------------------------------------
TextureManager
============================================================================*/
#ifndef TEXTURE_H 
#define TEXTURE_H

#include <d3d11.h>
#include <DirectXMath.h>
#include <string>

void Texture_Initialize(); 
void Texture_Finalize();

int Texture_Load(const wchar_t* pFileName, bool bMipMap = true);
constexpr int TEXTURE_INVALID_ID = -1;

bool Texture_Load(const std::string& label, const wchar_t* pFileName, bool bMipMap = true);
int  Texture_Register(ID3D11ShaderResourceView* srv);
bool Texture_Load(const std::string& label, ID3D11ShaderResourceView* srv);

void Texture_Release(int texture_id);
void Texture_ForceRelease(int texture_id);
void Texture_Release(const int* pTextureIDs, int count);
void Texture_AllRelease();

void Texture_SetTexture(int texture_id);

DirectX::XMUINT2 Texture_GetSize(int texture_id);
unsigned int Texture_GetWidth(int texture_id);
unsigned int Texture_GetHeight(int texture_id);

DirectX::XMUINT2 Texture_GetSize(const std::string& label);
unsigned int Texture_GetWidth(const std::string& label);
unsigned int Texture_GetHeight(const std::string& label);

//texture_labeltoid
//texture_filenametoid


#endif