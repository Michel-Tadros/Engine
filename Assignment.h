#pragma once

#include "Module.h"
#include "DebugDrawPass.h"
#include <vector>
#include <chrono>
#include "ImGuiPass.h"
#include "Camera.h"

class D3D12Module;
class ModuleResources;

class Assignment : public Module
{
public:
    Assignment(D3D12Module* d3d12, ModuleResources* resources);

    bool init() override;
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
    bool createSamplers();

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
    
    ImGuiPass* imguiPass = nullptr;
    static constexpr size_t FPS_HISTORY_SIZE = 120;
    std::vector<float> fpsLog;
    std::vector<float> msLog;
    size_t fpsLogIndex = 0;
    std::chrono::steady_clock::time_point lastFrameTime;
    bool firstFrame = true;
    Camera camera;
    bool showGrid = true;
    bool showAxis = true;
    ComPtr<ID3D12DescriptorHeap> samplerHeap;
    UINT samplerDescriptorSize = 0;
    static constexpr int SAMPLER_COUNT = 4;
    int selectedSampler = 0;
    bool focusKeyWasDown = false;
};