#pragma once

#include "Module.h"
#include "DebugDrawPass.h"

class D3D12Module;
class ModuleResources;

class Assignment : public Module
{
public:
    Assignment(D3D12Module* d3d12, ModuleResources* resources);

    bool init() override;
    bool renderFrame();
    void render() override;
    bool cleanUp() override;
    bool createTexture();

private:
    struct Vertex
    {
        Vector3 position;
        Vector2 uv;
    };

    bool createVertexBuffer();
    bool createRootSignature();
    bool createPipelineState();

    D3D12Module* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    DebugDrawPass* debugDraw = nullptr;

    Vertex vertices[6] =
    {
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(-1.0f,  1.0f, 0.0f), Vector2(-0.2f, -0.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },

        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },
        { Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f,  1.2f) }
    };

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipelineState;
    ComPtr<ID3D12Resource> texture;
    ComPtr<ID3D12DescriptorHeap> srvHeap;
};