#include "Globals.h"

#include "Assignment.h"
#include "D3D12Module.h"
#include "ModuleResources.h"
#include "ReadData.h"
#include "Keyboard.h"

#include <exception>

Assignment::Assignment(D3D12Module* d3d12, ModuleResources* resources) : d3d12(d3d12), resources(resources)
{}

bool Assignment::init()
{
    if (!d3d12 || !resources) return false;
    if (!createVertexBuffer()) return false;
    if (!createTexture()) return false;
    if (!createSamplers()) return false;
    if (!createRootSignature()) return false;
    if (!createPipelineState()) return false;
    debugDraw = new DebugDrawPass(d3d12->getDevice(),d3d12->getCommandQueue());
    imguiPass = new ImGuiPass(d3d12->getDevice(),d3d12->getWindowHandle());
    return true;
}

bool Assignment::createVertexBuffer()
{
    const UINT64 bufferSize = sizeof(vertices);

    if (!resources->CreateDefaultBuffer(vertices,bufferSize,vertexBuffer))
    {
        return false;
    }
    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.SizeInBytes = static_cast<UINT>(bufferSize);
    vertexBufferView.StrideInBytes = sizeof(Vertex);
    return true;
}

bool Assignment::createRootSignature()
{
    CD3DX12_ROOT_PARAMETER rootParameters[3] = {};

    CD3DX12_DESCRIPTOR_RANGE srvRange;
    srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV,1,0,0);
    CD3DX12_DESCRIPTOR_RANGE samplerRange;
    samplerRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER,1,0);

    // Root parameter 0: MVP matrix.
    rootParameters[0].InitAsConstants(static_cast<UINT>(sizeof(Matrix) / sizeof(UINT32)),0,0,D3D12_SHADER_VISIBILITY_VERTEX);

    // Root parameter 1: Texture SRV at t0.
    rootParameters[1].InitAsDescriptorTable(1,&srvRange,D3D12_SHADER_VISIBILITY_PIXEL);

    // Root parameter 2: Dynamic sampler at s0.
    rootParameters[2].InitAsDescriptorTable(1,&samplerRange,D3D12_SHADER_VISIBILITY_PIXEL);
    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;

    // No static samplers: sampler is now dynamic.
    rootSignatureDesc.Init(3,rootParameters,0,nullptr,D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
    ComPtr<ID3DBlob> signatureBlob;
    ComPtr<ID3DBlob> errorBlob;
    HRESULT hr = D3D12SerializeRootSignature(&rootSignatureDesc,D3D_ROOT_SIGNATURE_VERSION_1,&signatureBlob,&errorBlob);
    if (FAILED(hr)) return false;
    hr = d3d12->getDevice()->CreateRootSignature(0,signatureBlob->GetBufferPointer(),signatureBlob->GetBufferSize(),IID_PPV_ARGS(&rootSignature));
    return SUCCEEDED(hr);
}

bool Assignment::createPipelineState()
{
    std::vector<uint8_t> dataVS;
    std::vector<uint8_t> dataPS;

    try
    {
        dataVS = DX::ReadData(L"AssignmentVS.cso");
        dataPS = DX::ReadData(L"AssignmentPS.cso");
    }
    catch (const std::exception&)
    {
        return false;
    }

    D3D12_INPUT_ELEMENT_DESC inputLayout[] =
    {
        {
            "MY_POSITION",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            0,
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            0
        },
        {
            "TEXCOORD", 
            0,
            DXGI_FORMAT_R32G32_FLOAT,
            0, 
            D3D12_APPEND_ALIGNED_ELEMENT,
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 
            0
        }
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};

    psoDesc.pRootSignature = rootSignature.Get();

    psoDesc.VS =
    {
        dataVS.data(),
        dataVS.size()
    };

    psoDesc.PS =
    {
        dataPS.data(),
        dataPS.size()
    };

    psoDesc.InputLayout =
    {
        inputLayout,
        static_cast<UINT>(_countof(inputLayout))
    };

    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.SampleDesc.Count = 1;
    psoDesc.SampleDesc.Quality = 0;
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
    psoDesc.DepthStencilState.DepthEnable = FALSE;
    psoDesc.DepthStencilState.StencilEnable = FALSE;
    HRESULT hr = d3d12->getDevice()->CreateGraphicsPipelineState(&psoDesc,IID_PPV_ARGS(&pipelineState));
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
    return SUCCEEDED(hr);
}

void Assignment::render()
{
    IDXGISwapChain3* swapChain = d3d12->getSwapChain();
    if (!swapChain) return ;
    const UINT frameIndex = swapChain->GetCurrentBackBufferIndex();
    const auto currentTime = std::chrono::steady_clock::now();
    float deltaTime = 0.0f;
    if (!firstFrame)
    {
        deltaTime = std::chrono::duration<float>(currentTime - lastFrameTime).count();
    }
    lastFrameTime = currentTime;
    firstFrame = false;
    if (deltaTime > 0.0f)
    {
        const float fps = 1.0f / deltaTime;
        const float milliseconds = deltaTime * 1000.0f;
        if (fpsLog.size() < FPS_HISTORY_SIZE)
        {
            fpsLog.push_back(fps);
            msLog.push_back(milliseconds);
        }
        else
        {
            fpsLog[fpsLogIndex] = fps;
            msLog[fpsLogIndex] = milliseconds;

            fpsLogIndex = (fpsLogIndex + 1) % FPS_HISTORY_SIZE;
        }
    }
    if (!d3d12->waitForFrame(frameIndex)) return;
    imguiPass->startFrame();
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 200), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Settings"))
    {
        ImGui::SetWindowFontScale(0.8f);
        ImGui::Text("Scene Options");
        ImGui::Checkbox("Show Grid", &showGrid);
        ImGui::Checkbox("Show Axis", &showAxis);
        ImGui::Separator();
        ImGui::Text("Texture Sampler");
        const char* samplerNames[] =
        {
           "Linear/Wrap",
           "Linear/Clamp",
           "Point/Wrap",
           "Point/Clamp"
        };
        ImGui::Combo("Sampler",&selectedSampler,samplerNames,SAMPLER_COUNT);
        ImGui::Separator();
        ImGui::Text("Performance");
        char title[64];
        if (!fpsLog.empty())
        {
            sprintf_s(title,"Framerate: %.1f FPS",fpsLog.back());
            ImGui::PlotHistogram(
                "##framerate",
                fpsLog.data(),
                static_cast<int>(fpsLog.size()),
                static_cast<int>(fpsLog.size() == FPS_HISTORY_SIZE ? fpsLogIndex : 0),
                title,
                0.0f,
                100.0f,
                ImVec2(310, 100));
        }
        if (!msLog.empty())
        {
            sprintf_s(title,"Milliseconds: %.2f ms",msLog.back());
            ImGui::PlotHistogram(
                "##milliseconds",
                msLog.data(),
                static_cast<int>(msLog.size()),
                static_cast<int>(msLog.size() == FPS_HISTORY_SIZE ? fpsLogIndex : 0),
                title,
                0.0f,
                40.0f,
                ImVec2(310, 100));
        }
    }
    ImGui::End();
    ID3D12CommandAllocator* allocator = d3d12->commandAllocators[frameIndex].Get();
    ID3D12GraphicsCommandList* commandList = d3d12->commandList.Get();
    HRESULT hr = allocator->Reset();
    if (FAILED(hr)) return;
    hr = commandList->Reset(allocator,pipelineState.Get());
    if (FAILED(hr)) return;
    ID3D12Resource* backBuffer = d3d12->getBackBuffer(frameIndex);
    D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getRTV(frameIndex);
    // PRESENT -> RENDER_TARGET
    auto barrierToRT = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer,D3D12_RESOURCE_STATE_PRESENT,D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrierToRT);
    // Set and clear the render target.
    D3D12_CPU_DESCRIPTOR_HANDLE dsv = d3d12->getDSV();
    commandList->OMSetRenderTargets(1,&rtv,FALSE,&dsv);
    const FLOAT clearColor[] =
    {
        0.2f, 0.2f, 0.2f, 1.0f
    };
    commandList->ClearRenderTargetView(rtv,clearColor,0,nullptr);
    commandList->ClearDepthStencilView(dsv,D3D12_CLEAR_FLAG_DEPTH,1.0f,0,0,nullptr);

    // Set the root signature.
    commandList->SetGraphicsRootSignature(rootSignature.Get());
    // Bind both the SRV heap and sampler heap.
    ID3D12DescriptorHeap* descriptorHeaps[] =
    {
        srvHeap.Get(),
        samplerHeap.Get()
    };
    commandList->SetDescriptorHeaps(static_cast<UINT>(_countof(descriptorHeaps)),descriptorHeaps);
    // Root parameter 1: Texture SRV.
    commandList->SetGraphicsRootDescriptorTable(1,srvHeap->GetGPUDescriptorHandleForHeapStart());
    // Root parameter 2: Selected sampler.
    D3D12_GPU_DESCRIPTOR_HANDLE samplerHandle = samplerHeap->GetGPUDescriptorHandleForHeapStart();
    samplerHandle.ptr += static_cast<UINT64>(selectedSampler) * samplerDescriptorSize;
    commandList->SetGraphicsRootDescriptorTable(2,samplerHandle);
    DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
    hr = swapChain->GetDesc1(&swapChainDesc);
    if (FAILED(hr)) return;
    const FLOAT width = static_cast<FLOAT>(swapChainDesc.Width);
    const FLOAT height = static_cast<FLOAT>(swapChainDesc.Height);
    if (height <= 0.0f) return;
    const float aspect = width / height;
    camera.SetAspectRatio(aspect);
    camera.Update(deltaTime);
    const auto keyboard = Keyboard::Get().GetState();
    const bool focusKeyDown = keyboard.IsKeyDown(Keyboard::F);
    if (focusKeyDown && !focusKeyWasDown)
    {
        camera.Focus(Vector3::Zero, 1.4142f);
    }
    focusKeyWasDown = focusKeyDown;

    // Model matrix.
    Matrix model = Matrix::Identity;

    // Camera matrices.
    Matrix view = camera.GetViewMatrix();
    Matrix proj = camera.GetProjectionMatrix();

    // Compose and transpose the MVP matrix.
    Matrix mvp = (model * view * proj).Transpose();
    
    // Upload the 16 DWORDs to root parameter 0.
    commandList->SetGraphicsRoot32BitConstants(0,static_cast<UINT>(sizeof(Matrix) / sizeof(UINT32)),&mvp,0);
    
    // Set the vertex buffer.
    commandList->IASetVertexBuffers(0,1,&vertexBufferView);
    
    // Get the swap-chain dimensions.
    D3D12_VIEWPORT viewport =
    {
        0.0f,
        0.0f,
        width,
        height,
        0.0f,
        1.0f
    };

    D3D12_RECT scissor =
    {
        0,
        0,
        static_cast<LONG>(width),
        static_cast<LONG>(height)
    };
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissor);
    // Set triangle topology.
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    // Draw the three vertices.
    commandList->DrawInstanced(6, 1, 0, 0);
    if (showGrid)
    {
        dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f,dd::colors::LightGray);
    }
    if (showAxis)
    {
        dd::axisTriad(ddConvert(Matrix::Identity),0.1f, 1.0f);
    }
    debugDraw->record(commandList,static_cast<uint32_t>(width),static_cast<uint32_t>(height),view,proj);
    imguiPass->record(commandList);
    // RENDER_TARGET -> PRESENT
    auto barrierToPresent = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrierToPresent);
    hr = commandList->Close();
    if (FAILED(hr)) return;

    ID3D12CommandList* commandLists[] =
    {
        commandList
    };
    d3d12->getCommandQueue()->ExecuteCommandLists(1,commandLists);
    
    // Present the completed frame.
    hr = swapChain->Present(1, 0);
    if (FAILED(hr)) return;

    // Signal a unique fence value for this submission.
    const UINT64 fenceValue = d3d12->nextFenceValue++;
    hr = d3d12->getCommandQueue()->Signal(d3d12->fence.Get(),fenceValue);
    if (FAILED(hr)) return;
    d3d12->fenceValues[frameIndex] = fenceValue;
    return;
}

bool Assignment::cleanUp()
{
    if (d3d12 && !d3d12->Flush()) return false;
    pipelineState.Reset();
    rootSignature.Reset();
    vertexBuffer.Reset();
    texture.Reset();
    srvHeap.Reset();
    samplerHeap.Reset();
    delete debugDraw;
    debugDraw = nullptr;
    delete imguiPass;
    imguiPass = nullptr;
    return true;
}

bool Assignment::createTexture()
{
    // Load the DDS texture.
    if (!resources->CreateTextureFromDDS(L"Game/Assets/Textures/dog.dds",texture))
    {
        return false;
    }

    // Create a shader-visible SRV heap.
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = 1;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    HRESULT hr = d3d12->getDevice()->CreateDescriptorHeap(&heapDesc,IID_PPV_ARGS(&srvHeap));
    if (FAILED(hr)) return false;

    // Create the SRV for the entire texture.
    d3d12->getDevice()->CreateShaderResourceView(texture.Get(),nullptr,srvHeap->GetCPUDescriptorHandleForHeapStart());
    return true;
}

bool Assignment::createSamplers()
{
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = SAMPLER_COUNT;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    HRESULT hr = d3d12->getDevice()->CreateDescriptorHeap(&heapDesc,IID_PPV_ARGS(&samplerHeap));
    if (FAILED(hr)) return false;
    samplerDescriptorSize =d3d12->getDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    D3D12_SAMPLER_DESC samplers[SAMPLER_COUNT] = {};

    //Wrap + Bilinear
    samplers[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    samplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;

    //Clamp + Bilinear
    samplers[1].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    samplers[1].AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplers[1].AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplers[1].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;

    //Wrap + Point
    samplers[2].Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    samplers[2].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplers[2].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplers[2].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;

    //Clamp + Point
    samplers[3].Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    samplers[3].AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplers[3].AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplers[3].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;

    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = samplerHeap->GetCPUDescriptorHandleForHeapStart();

    for (int i = 0; i < SAMPLER_COUNT; ++i)
    {
        samplers[i].MipLODBias = 0.0f;
        samplers[i].MaxAnisotropy = 1;
        samplers[i].ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
        samplers[i].MinLOD = 0.0f;
        samplers[i].MaxLOD = D3D12_FLOAT32_MAX;

        d3d12->getDevice()->CreateSampler(&samplers[i],cpuHandle);
        cpuHandle.ptr += samplerDescriptorSize;
    }
    return true;
}