///*/*============================================================================
//Contents   :  [skinned_model.h]
//
//Author     : Chin Qing You
//LastUpdate : 2026/12/17
//-----------------------------------------------------------------------------
//
//============================================================================*/
//#include "skinned_model.h"
//
//#include <assert.h>
//#include <DirectXMath.h>
//
//#include "WICTextureLoader11.h"
//#include "direct3d.h"
//#include "texture.h"
//#include "shader_constant.h"
//#include "render_state.h"
//
//using namespace DirectX;
//
//struct SkinnedVertex
//{
//	XMFLOAT3 position{};
//	XMFLOAT3 normal{};
//	XMFLOAT4 color{};
//	XMFLOAT2 texcoord{};
//	unsigned int bone[4]{};
//	float bone_weights[4]{};
//};
//
//SkinnedModel::~SkinnedModel()
//{
//	for (unsigned int m = 0; m < AiScene->mNumMeshes; m++)
//	{
//		VertexBuffer[m]->Release();
//		IndexBuffer[m]->Release();
//	}
//
//	delete[] VertexBuffer;
//	delete[] IndexBuffer;
//
//	for (std::pair<const std::string, ID3D11ShaderResourceView*> pair : Texture)
//	{
//		if (pair.second) { pair.second->Release(); }
//	}
//
//	aiReleaseImport(AiScene);
//}
//
//void SkinnedModel::Load(const char* FileName, float scale, bool bBlender)
//{
//	XMFLOAT3 vmin{}, vmax{};
//	bool first = true;
//
//	AiScene = aiImportFile(FileName, aiProcessPreset_TargetRealtime_MaxQuality | aiProcess_ConvertToLeftHanded);
//	assert(AiScene);
//
//	CreateBone(AiScene->mRootNode);
//
//	VertexBuffer = new ID3D11Buffer * [AiScene->mNumMeshes];
//	IndexBuffer = new ID3D11Buffer * [AiScene->mNumMeshes];	
//
//	for (unsigned int m = 0; m < AiScene->mNumMeshes; m++)
//	{
//		aiMesh* mesh = AiScene->mMeshes[m];
//
//		// 頂点バッファ生成
//		{
//			SkinnedVertex* vertex = new SkinnedVertex[mesh->mNumVertices];
//
//			for (unsigned int v = 0; v < mesh->mNumVertices; v++)
//			{
//				if (bBlender) {
//					vertex[v].position = XMFLOAT3(mesh->mVertices[v].x * scale, -mesh->mVertices[v].z * scale, mesh->mVertices[v].y * scale);
//					vertex[v].normal = XMFLOAT3(mesh->mNormals[v].x, -mesh->mNormals[v].z, mesh->mNormals[v].y);
//				}
//				else {
//					vertex[v].position = XMFLOAT3(mesh->mVertices[v].x * scale, mesh->mVertices[v].y * scale, mesh->mVertices[v].z * scale);
//					vertex[v].normal = XMFLOAT3(mesh->mNormals[v].x, mesh->mNormals[v].y, mesh->mNormals[v].z);
//				}
//
//				vertex[v].color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
//				vertex[v].texcoord = XMFLOAT2(mesh->mTextureCoords[0][v].x, mesh->mTextureCoords[0][v].y);
//
//				// bone info and weights
//				for (int b = 0; b < 4; b++)
//				{
//					vertex[v].bone[b] = 0;
//					vertex[v].bone_weights[b] = 0.0f;
//				}
//
//				// add bone and weight info
//				for (unsigned int b = 0; b < mesh->mNumBones; b++)
//				{
//					aiBone* bone = mesh->mBones[b];
//					int index = BoneIndex[bone->mName.C_Str()];
//					aiMatrix4x4 offset_matrix = bone->mOffsetMatrix;
//					aiTransposeMatrix4(&offset_matrix);
//					memcpy((void*)&Bones[index].m_offset_matrix, &offset_matrix, sizeof(float) * 16);
//					for (unsigned int w = 0; w < bone->mNumWeights; w++)
//					{
//						aiVertexWeight weight = bone->mWeights[w];
//						for (int i = 0; i < 4; i++)
//						{
//							if (vertex[weight.mVertexId].bone_weights[i] == 0.0f)
//							{
//								vertex[weight.mVertexId].bone[i] = index;
//								vertex[weight.mVertexId].bone_weights[i] = weight.mWeight;
//								break;
//							}
//						}
//					}
//				}
//			}
//
//			D3D11_BUFFER_DESC bd{};
//			bd.Usage = D3D11_USAGE_IMMUTABLE;
//			bd.ByteWidth = sizeof(SkinnedVertex) * mesh->mNumVertices;
//			bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
//			bd.CPUAccessFlags = 0;
//
//			D3D11_SUBRESOURCE_DATA sd{};
//			sd.pSysMem = vertex;
//
//			Direct3D_GetDevice()->CreateBuffer(&bd, &sd, &VertexBuffer[m]);
//
//			delete[] vertex;
//		}
//
//		// インデックスバッファ生成
//		{
//			unsigned int* index = new unsigned int[mesh->mNumFaces * 3];
//
//			for (unsigned int f = 0; f < mesh->mNumFaces; f++)
//			{
//				const aiFace* face = &mesh->mFaces[f];
//
//				assert(face->mNumIndices == 3);
//
//				index[f * 3 + 0] = face->mIndices[0];
//				index[f * 3 + 1] = face->mIndices[1];
//				index[f * 3 + 2] = face->mIndices[2];
//			}
//
//			D3D11_BUFFER_DESC bd{};
//			bd.Usage = D3D11_USAGE_DEFAULT;
//			bd.ByteWidth = sizeof(unsigned int) * mesh->mNumFaces * 3;
//			bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
//			bd.CPUAccessFlags = 0;
//
//			D3D11_SUBRESOURCE_DATA sd{};
//			sd.pSysMem = index;
//
//			Direct3D_GetDevice()->CreateBuffer(&bd, &sd, &IndexBuffer[m]);
//
//			delete[] index;
//		}
//
//	}
//
//	g_TextureWhiteId = Texture_Load(L"assets/textures/model_white.png");
//
//	// FBXにテクスチャが内包されている場合
//	for (unsigned int i = 0; i < AiScene->mNumTextures; i++)
//	{
//		aiTexture* aitexture = AiScene->mTextures[i];
//
//		ID3D11ShaderResourceView* texture;
//		ID3D11Resource* resource;
//
//		CreateWICTextureFromMemory(
//			Direct3D_GetDevice(),
//			Direct3D_GetDeviceContext(),
//			(const uint8_t*)aitexture->pcData,
//			(size_t)aitexture->mWidth,
//			&resource,
//			&texture);
//
//		assert(texture);
//
//		resource->Release(); // !!!!!!!!!!
//
//		Texture[aitexture->mFilename.data] = texture;
//	}
//
//	// fbxのファイルパスだけ取得
//	const std::string modelPath(FileName);
//
//	// 最後の '/' または '\\' の位置を探す（Windows対応）
//	size_t pos = modelPath.find_last_of("/\\");
//	std::string directory;
//
//	if (pos != std::string::npos) {
//		directory = modelPath.substr(0, pos);  // ファイル名を除いた部分
//	}
//	else {
//		directory = "";  // パスに区切りがない場合（ファイル名のみ）
//	}
//
//	// テクスチャがFBXとは別に用意されている場合
//	for (unsigned int m = 0; m < AiScene->mNumMeshes; m++)
//	{
//		aiString filename;
//		aiMaterial* aimaterial = AiScene->mMaterials[AiScene->mMeshes[m]->mMaterialIndex];
//		aimaterial->GetTexture(aiTextureType_DIFFUSE, 0, &filename);
//
//		if (filename.length == 0) {
//			continue;
//		}
//
//		if (Texture.count(filename.C_Str())) {
//			continue;
//		}
//
//		// テクスチャパスに余計なフォルダ名があったらカット
//		std::string str_filename = filename.C_Str();
//		size_t n = str_filename.find_last_of("\\/");
//		str_filename = str_filename.substr(n + 1);
//
//		if (Texture.count(str_filename)) {
//			continue;
//		}
//
//		ID3D11ShaderResourceView* texture;
//		ID3D11Resource* resource;
//
//		std::string texfilename = directory + "/" + str_filename;
//
//		int len = MultiByteToWideChar(CP_UTF8, 0, texfilename.c_str(), -1, nullptr, 0);
//		wchar_t* pWideFilename = new wchar_t[len];
//		MultiByteToWideChar(CP_UTF8, 0, texfilename.c_str(), -1, pWideFilename, len);
//
//		CreateWICTextureFromFile(
//			Direct3D_GetDevice(),
//			Direct3D_GetDeviceContext(),
//			pWideFilename,
//			&resource,
//			&texture);
//
//		delete[] pWideFilename;
//
//		assert(texture);
//
//		resource->Release(); // !!!!!!!!!!
//
//		Texture[filename.C_Str()] = texture;
//	}
//
//	// --- per-mesh texture + color, looked up once here ---
///*	const unsigned int mesh_count = AiScene->mNumMeshes;
//	MeshTexture = new ID3D11ShaderResourceView * [mesh_count];
//	MeshColor = new XMFLOAT4[mesh_count];
//
//	for (unsigned int m = 0; m < mesh_count; m++)
//	{
//		aiMaterial* aimaterial = AiScene->mMaterials[AiScene->mMeshes[m]->mMaterialIndex];
//
//		MeshTexture[m] = nullptr;
//		MeshColor[m] = { 1.0f, 1.0f, 1.0f, 1.0f };
//
//		aiString filename;
//		aimaterial->GetTexture(aiTextureType_DIFFUSE, 0, &filename);
//
//		if (filename.length != 0)
//		{
//			auto it = Texture.find(filename.C_Str());
//
//			if (it == Texture.end())
//			{
//				// the loop above sometimes stores the name without its folders
//				std::string name = filename.C_Str();
//				it = Texture.find(name.substr(name.find_last_of("\\/") + 1));
//			}
//
//			if (it != Texture.end()) { MeshTexture[m] = it->second; }
//		}
//
//		if (!MeshTexture[m])
//		{
//			// no texture: white texture tinted with the material's diffuse color
//			aiColor3D diffuse(1.0f, 1.0f, 1.0f);
//			aimaterial->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse);
//			MeshColor[m] = { diffuse.r, diffuse.g, diffuse.b, 1.0f };
//		}
//	}*/
//}
//
//void SkinnedModel::LoadAnimation(const char* FileName, const char* AnimationName)
//{
//	m_Animation[AnimationName] = aiImportFile(FileName, aiProcessPreset_TargetRealtime_MaxQuality | aiProcess_ConvertToLeftHanded);
//	assert(m_Animation[AnimationName]);
//}
//
//void SkinnedModel::Update(float delta_time)
//{}
//
//void SkinnedModel::SetAnimation(const char* AnimationName, int frame)
//{}
//
//void SkinnedModel::Draw(const DirectX::XMMATRIX & mtxWorld) const
//{}
//
//void SkinnedModel::CreateBone(aiNode * node)
//{}
//
//void SkinnedModel::UpdateBoneMatrix(aiNode * node, const DirectX::XMMATRIX & parent_matrix)
//{}*/
