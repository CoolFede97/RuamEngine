#include "Engine.h"
#include "GameCamera.h"
#include "KeyCode.h"
#include "PhysicsManager.h"
#include "Renderer.h"
#include "Input.h"
#include "RenderingCore.h"
#include "RuamTime.h"
#include "Editor.h"
#include "EventManager.h"
#include "SaveSystem.h"
#include "Scene.h"
#include "SceneManager.h"
#include "Serial.h"
#include "ComponentsInitializer.h"

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

namespace RuamEngine
{
    bool Engine::s_initialized = false;
    bool Engine::s_started = false;
    bool Engine::s_shuttingDown = false;

    RuamConfig Engine::s_config;
    EngineState Engine::s_state = EngineState::EditorMode;

    void Engine::Init()
    {
        if (s_initialized)
        {
            std::cerr << "Can't call Engine::SetUp() because the engine is already set up\n";
            return;
        }
        Renderer::Init();
        ComponentsInitializer::InitComponents();
        Editor::InitializeGeneratedComponents();

  		Input::SetWindow(Renderer::GetWindow());
  		Input::SetUp(Renderer::GetWindow());
  		IMGUI_CHECKVERSION();
  		ImGui::CreateContext();
  		ImGuiIO& io = ImGui::GetIO();
        ImFont* regularFont = io.Fonts->AddFontFromFileTTF((std::string(PROJECT_ROOT_DIR)+"/"+"RuamCore/Fonts/AdwaitaMonoNerdFont-Regular.ttf").c_str());
        ImFont* BoldFont = io.Fonts->AddFontFromFileTTF((std::string(PROJECT_ROOT_DIR)+"/"+"RuamCore/Fonts/AdwaitaMonoNerdFont-Bold.ttf").c_str());
        ImFont* largerRegularFont = io.Fonts->AddFontFromFileTTF((std::string(PROJECT_ROOT_DIR)+"/"+"RuamCore/Fonts/AdwaitaMonoNerdFont-Regular.ttf").c_str(), 24.0f);
        ImFont* largerBoldFont = io.Fonts->AddFontFromFileTTF((std::string(PROJECT_ROOT_DIR)+"/"+"RuamCore/Fonts/AdwaitaMonoNerdFont-Bold.ttf").c_str(), 24.0f);
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

  		ImGui_ImplGlfw_InitForOpenGL(Renderer::GetWindow(), true);
  		ImGui_ImplOpenGL3_Init();

  		ImGui::StyleColorsDark();

    	SceneManager::UpdateScenes();
        s_initialized = true;
    }

    void Engine::Start()
    {
        if (!CheckIfInitiable()) return;

        s_started = true;

       	unsigned int frameCount = 0;

        if (SceneManager::Scenes().size()>0) SceneManager::EnqueueSceneChange(SceneManager::Scenes()[0], true);

  		while (!Renderer::WindowShouldClose())
  		{
  		    // std::cout << "Frame count: " << frameCount++ << "----------------\n";
    		CheckIfWantToSaveChanges();
 			SceneManager::CheckForSceneChange();

            ImGuiStartNewFrame();

            Scene* scene = SceneManager::ActiveScene();

            if (scene)
            {
                scene->flushDestroyedEntities(); // This one goes first because it filters more components
                scene->flushDestroyedComponents();
            }

            Editor::UpdateHierarchy();
            Editor::UpdateInspector();
            Editor::UpdateSceneManager();
            Editor::UpdateViewport(Renderer::s_editorFrameBuffer.get(), "Editor", true);
            Editor::UpdateViewport(Renderer::s_gameFrameBuffer.get(), "Game", false);
            Editor::UpdateCameraTransform();


 			RuamTime::Update();

 			EventManager::HandleEvents();

 			if (scene)
 			{
                UpdateEngineState(scene);
				scene->tick();
				if (s_state == EngineState::GameMode) PhysicsManager::Update();
 			}

            if (!SceneManager::SceneChange() && scene)
 			{
                Renderer::s_editorFrameBuffer->bind();
     			Renderer::ClearScreen();
          		Renderer::Draw(Editor::Camera());
                Renderer::s_editorFrameBuffer->unbind();

                if (GameCamera::GetMainCamera())
                {
                    Renderer::s_gameFrameBuffer->bind();
                    Renderer::ClearScreen();
                   	Renderer::Draw(*GameCamera::GetMainCamera());
                    Renderer::s_gameFrameBuffer->unbind();
                }
            }

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            Renderer::ClearScreen();
            ImGui::Render();
           	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            Renderer::EndDraw();
            Input::UpdateInput();
            glfwPollEvents();

            SceneManager::CheckForSceneDeletion();
    	}
        s_shuttingDown = true;
    	// Cleanup
        SceneManager::s_activeScene = nullptr;
        ImGuiShutdown();
    	Renderer::Shutdown();
    }

    void Engine::UpdateEngineState(Scene* scene)
    {
        if (Input::GetKey(KeyCode::LeftControl_Key) && Input::GetKeyDown(KeyCode::P_Key))
        {
            if (s_state == EngineState::EditorMode)
            {
                if (Editor::NeedsComponentRecompile())
                {
                    Editor::ShowComponentRecompilePopup();
                    std::cerr << "Cannot enter Game Mode while generated components need a rebuild and restart.\n";
                    return;
                }
                s_state = EngineState::GameMode;
                std::cout << "Entered into Game Mode\n";
            }
            else
            {
                SceneManager::EnqueueSceneChange(scene->name(), false);
                s_state = EngineState::EditorMode;
                std::cout << "Entered into Editor Mode\n";
            }
        }
    }

    bool Engine::CheckIfInitiable()
    {
        if (s_started)
        {
            std::cerr << "Can't call Engine::Init() because the engine is already initialized\n";
            return false;
        }
        return true;
    }

    void Engine::CheckIfWantToSaveChanges()
    {
    	if (Input::GetKey(KeyCode::LeftControl_Key) && Input::GetKeyDown(KeyCode::S_Key))
     	{
            if (s_state == EngineState::EditorMode) SaveSystem::SaveCurrentScene();
            else std::cerr << "Can't save scene during game mode!\n"; // TODO UI
     	}
    }

    void Engine::ImGuiStartNewFrame()
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void Engine::ImGuiShutdown()
    {
        ImGui_ImplOpenGL3_Shutdown();
       	ImGui_ImplGlfw_Shutdown();
       	ImGui::DestroyContext();
    }

    void Engine::LoadRuamConfig()
    {
   		s_config = Serial::DeserializeRuamConfig(SaveSystem::LoadJsonRuamConfig());
    }
}
