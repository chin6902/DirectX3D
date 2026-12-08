/*============================================================================
Contents   :  [texture.cpp]

Author     : Chin Qing You
LastUpdate : 2026/12/08
-----------------------------------------------------------------------------
TextureManager
============================================================================*/
#include <string>
#include <unordered_map>
#include <DirectXMath.h>

#include "texture.h"
#include "direct3d.h"
#include "WICTextureLoader11.h"

using namespace DirectX;
using namespace std;

static constexpr int TEXTURE_MAX = 1024;

struct Texture
{
	wstring filename; 
	unsigned int width = 0;
	unsigned int height = 0;
	int ref_count = 0;

	ID3D11Resource* pTexture{ nullptr };
	ID3D11ShaderResourceView* pTextureView{ nullptr };
};

static Texture g_Textures[TEXTURE_MAX]{};
static unordered_map<wstring, int> g_TextureLookupByFile;  
static unordered_map<string, int>  g_TextureLookupByLabel; 

static int FindFreeSlot()
{
	for (int i = 0; i < TEXTURE_MAX; i++)
	{ 
		if (!g_Textures[i].pTextureView)
		{
			return i;
		}
	}

	return TEXTURE_INVALID_ID;
}

static void ReadSize(Texture& t)
{
	t.width = 0;
	t.height = 0;

	if (!t.pTexture)
	{
		return;
	}

	ID3D11Texture2D* pTex2D = nullptr;
	if (SUCCEEDED(t.pTexture->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&pTex2D)))
	{
		D3D11_TEXTURE2D_DESC t2desc;
		pTex2D->GetDesc(&t2desc);
		t.width = t2desc.Width;
		t.height = t2desc.Height;
		SAFE_RELEASE(pTex2D); 
	}
}

// 参照カウントを無視して解放する（外部からは呼べない）
static void Texture_ForceRelease(int texture_id)
{
	if (texture_id < 0 || texture_id >= TEXTURE_MAX)
	{
		return;
	}

	Texture& t = g_Textures[texture_id];

	if (!t.filename.empty())
	{
		g_TextureLookupByFile.erase(t.filename);
	}

	for (auto it = g_TextureLookupByLabel.begin(); it != g_TextureLookupByLabel.end(); )
	{
		if (it->second == texture_id)
		{
			it = g_TextureLookupByLabel.erase(it); // erase は次の要素を返す
		}
		else
		{
			++it;
		}
	}

	SAFE_RELEASE(t.pTextureView);
	SAFE_RELEASE(t.pTexture);

	t.filename.clear();
	t.width = 0;
	t.height = 0;
	t.ref_count = 0;
}

static void ReleaseByID(int texture_id)
{
	if (!Texture_IsValid(texture_id))
	{
		return;
	}

	g_Textures[texture_id].ref_count--;

	if (g_Textures[texture_id].ref_count > 0)
	{
		return; // まだ誰かが使っている
	}

	Texture_ForceRelease(texture_id);
}

void Texture_Initialize()
{

}

void Texture_Finalize()
{
	Texture_AllRelease();
}

int Texture_Load(const wchar_t* pFileName, bool bMipMap)
{
	if (!pFileName || pFileName[0] == L'\0')
	{
		return TEXTURE_INVALID_ID;
	}

	// 同じファイル名が見つかったら、そのIDを返す（新しく作らない）
	auto it = g_TextureLookupByFile.find(pFileName);
	if (it != g_TextureLookupByFile.end())
	{
		g_Textures[it->second].ref_count++;
		return it->second;
	}

	int id = FindFreeSlot();
	if (id == TEXTURE_INVALID_ID)
	{
		MessageBoxW(nullptr, L"テクスチャの登録上限に達しました", pFileName, MB_OK | MB_ICONERROR);
		return TEXTURE_INVALID_ID;
	}

	Texture& t = g_Textures[id];
	HRESULT hr; // ミップマップの有無で読み込み関数を分ける

	if (bMipMap)
	{
		hr = CreateWICTextureFromFile(Direct3D_GetDevice(), Direct3D_GetDeviceContext(), pFileName, &t.pTexture, &t.pTextureView);
	}
	else
	{
		hr = CreateWICTextureFromFile(Direct3D_GetDevice(), pFileName, &t.pTexture, &t.pTextureView);
	}

	if (FAILED(hr))
	{
		SAFE_RELEASE(t.pTextureView);
		SAFE_RELEASE(t.pTexture);
		MessageBoxW(nullptr, L"テクスチャの読み込みに失敗しました", pFileName, MB_OK | MB_ICONERROR);
		return TEXTURE_INVALID_ID;
	}

	ReadSize(t);
	t.filename = pFileName;
	t.ref_count = 1;
	g_TextureLookupByFile[t.filename] = id;

	return id;
}

int Texture_Load(const string& label, const wchar_t* pFileName, bool bMipMap)
{
	if (label.empty())
	{
		return Texture_Load(pFileName, bMipMap);
	}

	auto it = g_TextureLookupByLabel.find(label);
	if (it != g_TextureLookupByLabel.end())
	{
		int id = it->second;

		// 同じラベルで別ファイル 
		if (!pFileName || g_Textures[id].filename != pFileName)
		{
			MessageBoxA(nullptr, label.c_str(), "ラベルが別のテクスチャで使用済みです", MB_OK | MB_ICONWARNING);
			return TEXTURE_INVALID_ID;
		}

		g_Textures[id].ref_count++;
		return id;
	}

	// ファイル重複チェックと ref_count++ は通常版に任せる
	int id = Texture_Load(pFileName, bMipMap);
	if (id != TEXTURE_INVALID_ID)
	{
		g_TextureLookupByLabel[label] = id;
	}

	return id;
}

int Texture_Register(ID3D11ShaderResourceView* srv)
{
	if (!srv)
	{
		return TEXTURE_INVALID_ID;
	}

	// 同じSRVが登録済みなら参照カウントだけ増やす
	for (int i = 0; i < TEXTURE_MAX; i++)
	{
		if (g_Textures[i].pTextureView == srv)
		{
			g_Textures[i].ref_count++;
			return i;
		}
	}

	int id = FindFreeSlot();
	if (id == TEXTURE_INVALID_ID)
	{
		MessageBoxW(nullptr, L"テクスチャの登録上限に達しました", L"Texture_Register", MB_OK | MB_ICONERROR);
		return TEXTURE_INVALID_ID;
	}

	Texture& t = g_Textures[id];
	t.pTextureView = srv;
	t.pTextureView->AddRef();      // マネージャーも所有者になる（呼び出し側は自分の分を自分でRelease）
	srv->GetResource(&t.pTexture); // GetResource は内部でAddRef済み → ForceReleaseで普通に解放できる
	ReadSize(t);
	t.filename.clear();            // ファイル由来ではない
	t.ref_count = 1;

	return id;
}

int Texture_Register(const string& label, ID3D11ShaderResourceView* srv)
{
	if (label.empty())
	{
		return Texture_Register(srv);
	}

	auto it = g_TextureLookupByLabel.find(label);
	if (it != g_TextureLookupByLabel.end())
	{
		int id = it->second;

		// 同じラベルで別SRV → 上書きせずバグとして知らせる
		if (g_Textures[id].pTextureView != srv)
		{
			MessageBoxA(nullptr, label.c_str(), "ラベルが別のテクスチャで使用済みです", MB_OK | MB_ICONWARNING);
			return TEXTURE_INVALID_ID;
		}

		g_Textures[id].ref_count++;
		return id;
	}

	int id = Texture_Register(srv);
	if (id != TEXTURE_INVALID_ID)
	{
		g_TextureLookupByLabel[label] = id;
	}

	return id;
}

int Texture_GetID(const string& label)
{
	auto it = g_TextureLookupByLabel.find(label);
	if (it == g_TextureLookupByLabel.end())
	{
		return TEXTURE_INVALID_ID;
	}

	return it->second;
}

bool Texture_IsValid(int texture_id)
{
	return texture_id >= 0 && texture_id < TEXTURE_MAX && g_Textures[texture_id].pTextureView;
}

void Texture_SetTexture(int texture_id, UINT slot)
{
	// 無効IDなら null をセット → 前のテクスチャが残らない（黒く表示されて気づける）
	ID3D11ShaderResourceView* srv = nullptr;

	if (Texture_IsValid(texture_id))
	{
		srv = g_Textures[texture_id].pTextureView;
	}

	Direct3D_GetDeviceContext()->PSSetShaderResources(slot, 1, &srv);
}

void Texture_SetTexture(const string& label, UINT slot)
{
	Texture_SetTexture(Texture_GetID(label), slot);
}

ID3D11ShaderResourceView* Texture_GetSRV(int texture_id)
{
	if (!Texture_IsValid(texture_id))
	{
		return nullptr;
	}

	return g_Textures[texture_id].pTextureView;
}

void Texture_Release(int& texture_id)
{
	ReleaseByID(texture_id);
	texture_id = TEXTURE_INVALID_ID; // 二回目の Release は何もしない
}

void Texture_Release(const int* pTextureIDs, int count)
{
	if (!pTextureIDs || count <= 0)
	{
		return;
	}

	for (int i = 0; i < count; i++)
	{
		ReleaseByID(pTextureIDs[i]);
	}
}

void Texture_Release(const string& label)
{
	ReleaseByID(Texture_GetID(label));
}

void Texture_AllRelease()
{
	// 先にマップを消す → ForceRelease 内のラベル走査が空回りで済む
	g_TextureLookupByFile.clear();
	g_TextureLookupByLabel.clear();

	for (int i = 0; i < TEXTURE_MAX; i++)
	{
		Texture_ForceRelease(i);
	}
}

DirectX::XMUINT2 Texture_GetSize(int texture_id)
{
	if (!Texture_IsValid(texture_id))
	{
		return { 0, 0 };
	}

	return { g_Textures[texture_id].width, g_Textures[texture_id].height };
}

unsigned int Texture_GetWidth(int texture_id)
{
	if (!Texture_IsValid(texture_id))
	{
		return 0;
	}

	return g_Textures[texture_id].width;
}

unsigned int Texture_GetHeight(int texture_id)
{
	if (!Texture_IsValid(texture_id))
	{
		return 0;
	}

	return g_Textures[texture_id].height;
}

DirectX::XMUINT2 Texture_GetSize(const string& label)
{
	return Texture_GetSize(Texture_GetID(label));
}

unsigned int Texture_GetWidth(const string& label)
{
	return Texture_GetWidth(Texture_GetID(label));
}

unsigned int Texture_GetHeight(const string& label)
{
	return Texture_GetHeight(Texture_GetID(label));
}