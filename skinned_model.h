///*============================================================================
//Contents   :  [skinned_model.h]
//              
//Author     : Chin Qing You
//LastUpdate : 2026/12/17
//-----------------------------------------------------------------------------
//
//============================================================================*/
//#ifndef SKINNED_MODEL_H
//#define SKINNED_MODEL_H
//
//#include <unordered_map>
//
//#include <d3d11.h>
//#include <DirectXMath.h>
//#include "assimp/cimport.h"
//#include "assimp/scene.h"
//#include "assimp/postprocess.h"
//#include "assimp/matrix4x4.h"
//#include "collision.h"
//#include "shader_constant.h"
//#pragma comment (lib, "assimp/assimp-vc143-mt.lib")
//
//struct Bone
//{
//	XMFLOAT4X4 m_offset_matrix{};
//	XMFLOAT4X4 m_animation_matrix{};
//	XMFLOAT4X3 m_final_matrix{};
//};
//
//class SkinnedModel
//{
//public:
//	~SkinnedModel();
//
//	void Load(const char* FileName, float scale = 1.0f, bool bBlender = false);
//	void LoadAnimation(const char* FileName, const char* AnimationName);
//
//	void Update(float delta_time);
//	void SetAnimation(const char* AnimationName, int frame);
//	void Draw(const DirectX::XMMATRIX& mtxWorld) const;
//
//	//const CollisionAABB& GetAABB() const { return m_AABB; }
//
//private:
//    const aiScene* AiScene = nullptr;
//
//	ID3D11Buffer** VertexBuffer = nullptr;
//	ID3D11Buffer** IndexBuffer = nullptr;
//
//	std::vector<Bone> Bones;
//	std::unordered_map<std::string, int> BoneIndex;
//	std::unordered_map<std::string, ID3D11ShaderResourceView*> Texture;
//
//	std::unordered_map<std::string, const aiScene*> m_Animation;
//
//	void CreateBone(aiNode* node);
//	void UpdateBoneMatrix(aiNode* node, const DirectX::XMMATRIX& parent_matrix);
//
//	static int g_TextureWhiteId{ -1 };
//};
//
//#endif
