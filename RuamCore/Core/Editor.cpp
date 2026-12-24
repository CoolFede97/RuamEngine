#include "Editor.h"
#include "Camera.h"
#include "Cursor.h"
#include "Entity.h"
#include "Component.h"
#include "GameCamera.h"
#include "KeyCode.h"
#include "SaveSystem.h"
#include "Scene.h"
#include "SceneManager.h"
#include "Input.h"
#include "Transform.h"
#include "EditorCamera.h"

#include "imgui.h"
#include <typeindex>
#include <utility>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <unordered_set>

namespace RuamEngine
{
	Entity* Editor::s_selectedEntity = nullptr;
	EditorCamera Editor::s_camera;
	std::vector<std::string> Editor::s_pendingComponents;
	bool Editor::s_showComponentRecompilePopup = false;

	namespace
	{
		const std::filesystem::path PendingComponentsPath =
			std::filesystem::path(PROJECT_ROOT_DIR) / ".ruamengine_pending_components";
		const std::filesystem::path ComponentsDirectory =
			std::filesystem::path(PROJECT_ROOT_DIR) / "assets" / "components";

		bool IsValidComponentName(const std::string& name)
		{
			if (name.empty() || !((name[0] >= 'A' && name[0] <= 'Z') || (name[0] >= 'a' && name[0] <= 'z')))
				return false;
			for (char character : name)
			{
				if (!((character >= 'A' && character <= 'Z') ||
					  (character >= 'a' && character <= 'z') ||
					  (character >= '0' && character <= '9') || character == '_'))
					return false;
			}

			static const std::unordered_set<std::string> reservedWords =
			{
				"alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor",
				"bool", "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t",
				"class", "compl", "concept", "const", "consteval", "constexpr", "constinit",
				"const_cast", "continue", "co_await", "co_return", "co_yield", "decltype",
				"default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit",
				"export", "extern", "false", "float", "for", "friend", "goto", "if", "inline",
				"int", "long", "mutable", "namespace", "new", "noexcept", "not", "not_eq",
				"nullptr", "operator", "or", "or_eq", "private", "protected", "public", "register",
				"reinterpret_cast", "requires", "return", "short", "signed", "sizeof", "static",
				"static_assert", "static_cast", "struct", "switch", "template", "this", "thread_local",
				"throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using",
				"virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq", "import", "module"
			};
			return !reservedWords.contains(name);
		}

		bool PathEntryExists(const std::filesystem::path& path)
		{
			std::error_code error;
			const auto status = std::filesystem::symlink_status(path, error);
			if (error == std::errc::no_such_file_or_directory) return false;
			return error || status.type() != std::filesystem::file_type::not_found;
		}

		bool GeneratedComponentFilesExist(const std::string& name)
		{
			std::error_code error;
			const bool headerExists = std::filesystem::is_regular_file(ComponentsDirectory / (name + ".h"), error);
			if (error || !headerExists) return false;
			const bool sourceExists = std::filesystem::is_regular_file(ComponentsDirectory / (name + ".cpp"), error);
			return !error && sourceExists;
		}

		bool WriteComponentFile(const std::filesystem::path& path, const std::string& contents)
		{
			std::ofstream file(path, std::ios::out | std::ios::binary);
			if (!file) return false;
			file.write(contents.data(), static_cast<std::streamsize>(contents.size()));
			file.flush();
			file.close();
			return !file.fail();
		}

		void PersistPendingComponents()
		{
			if (Editor::s_pendingComponents.empty())
			{
				std::error_code error;
				if (!std::filesystem::remove(PendingComponentsPath, error) && error)
					std::cerr << "Could not remove the generated-component marker: " << error.message() << '\n';
				return;
			}

			std::ofstream marker(PendingComponentsPath, std::ios::out | std::ios::trunc);
			if (!marker)
			{
				std::cerr << "Could not update the generated-component marker.\n";
				return;
			}
			for (const std::string& name : Editor::s_pendingComponents)
				marker << name << '\n';
			if (!marker)
				std::cerr << "Could not finish updating the generated-component marker.\n";
		}

		void PruneMissingGeneratedComponents()
		{
			for (const std::string& name : Component::compiledGeneratedComponentNames)
			{
				if (!GeneratedComponentFilesExist(name))
					Component::componentRegistry.erase(name);
			}

			auto pending = Editor::s_pendingComponents.begin();
			while (pending != Editor::s_pendingComponents.end())
			{
				if (GeneratedComponentFilesExist(*pending))
				{
					++pending;
					continue;
				}
				Component::componentRegistry.erase(*pending);
				pending = Editor::s_pendingComponents.erase(pending);
			}
			PersistPendingComponents();
		}
	}

	bool Editor::NeedsComponentRecompile()
	{
		return !s_pendingComponents.empty();
	}

	void Editor::ShowComponentRecompilePopup()
	{
		s_showComponentRecompilePopup = true;
	}

	const std::vector<std::string>& Editor::PendingComponentNames()
	{
		return s_pendingComponents;
	}

	void Editor::InitializeGeneratedComponents()
	{
		s_pendingComponents.clear();
		for (const std::string& name : Component::compiledGeneratedComponentNames)
		{
			if (!GeneratedComponentFilesExist(name))
				Component::componentRegistry.erase(name);
		}

		std::ifstream marker(PendingComponentsPath);
		std::string name;
		while (std::getline(marker, name))
		{
			if (!IsValidComponentName(name)) continue;
			if (!GeneratedComponentFilesExist(name)) continue;
			if (Component::componentRegistry.contains(name)) continue;

			if (std::find(s_pendingComponents.begin(), s_pendingComponents.end(), name) == s_pendingComponents.end())
				s_pendingComponents.push_back(name);
			Component::componentRegistry.emplace(name, ComponentFactory{
				[name](Entity* entity) -> Component* { return entity->addPendingComponent(name); }
			});
		}

		PersistPendingComponents();
	}

	bool Editor::CreateComponent(const std::string& name, std::string& error)
	{
		if (!IsValidComponentName(name))
		{
			error = "Use a valid C++ identifier (letters, digits, underscores; start with a letter).";
			return false;
		}
		if (!s_selectedEntity)
		{
			error = "Select an entity before creating a component.";
			return false;
		}
		PruneMissingGeneratedComponents();
		if (Component::componentRegistry.contains(name))
		{
			error = "A component with this name is already registered.";
			return false;
		}

		const std::filesystem::path headerPath = ComponentsDirectory / (name + ".h");
		const std::filesystem::path sourcePath = ComponentsDirectory / (name + ".cpp");
		const std::filesystem::path lockPath = ComponentsDirectory / ".component-generation.lock";
		std::error_code filesystemError;
		if (!std::filesystem::create_directory(lockPath, filesystemError))
		{
			error = "Another component is being created, or generation is locked.";
			return false;
		}

		bool headerCreated = false;
		bool sourceCreated = false;
		auto releaseLock = [&]()
		{
			std::error_code ignored;
			std::filesystem::remove(lockPath, ignored);
		};
		auto removeCreatedFiles = [&]()
		{
			std::error_code ignored;
			if (headerCreated) std::filesystem::remove(headerPath, ignored);
			if (sourceCreated) std::filesystem::remove(sourcePath, ignored);
		};

		if (PathEntryExists(headerPath) || PathEntryExists(sourcePath))
		{
			error = "A file with this component name already exists.";
			releaseLock();
			return false;
		}

		const std::string headerContents =
			"#pragma once\n"
			"// RUAMENGINE_GENERATED_COMPONENT: " + name + "\n"
			"#include \"Component.h\"\n\n"
			"namespace RuamEngine\n"
			"{\n"
			"    class " + name + " : public Component\n"
			"    {\n"
			"    public:\n"
			"        using Component::Component;\n\n"
			"        std::vector<FieldInfo> fields() override { return {}; }\n"
			"        void start() override;\n"
			"        void update() override;\n"
			"        void renderUpdate() override;\n"
			"        void renderStart() override;\n\n"
			"        DECL_REGISTER_COMPONENT(" + name + ");\n"
			"    };\n"
			"}\n";
		const std::string sourceContents =
			"#include \"" + name + ".h\"\n\n"
			"#include \"Entity.h\"\n\n"
			"namespace RuamEngine\n"
			"{\n"
			"    void " + name + "::start() {}\n"
			"    void " + name + "::update() {}\n"
			"    void " + name + "::renderUpdate() {}\n"
			"    void " + name + "::renderStart() {}\n\n"
			"    DEF_REGISTER_COMPONENT(" + name + ");\n"
			"}\n";

		headerCreated = true;
		if (!WriteComponentFile(headerPath, headerContents))
		{
			error = "Could not write the component header.";
			removeCreatedFiles();
			releaseLock();
			return false;
		}
		sourceCreated = true;
		if (!WriteComponentFile(sourcePath, sourceContents))
		{
			error = "Could not write the component source.";
			removeCreatedFiles();
			releaseLock();
			return false;
		}
		{
			std::ofstream marker(PendingComponentsPath, std::ios::out | std::ios::app);
			if (!marker || !(marker << name << '\n'))
			{
				error = "Could not persist the recompile-required warning.";
				removeCreatedFiles();
				releaseLock();
				return false;
			}
		}

		s_pendingComponents.push_back(name);
		Component::componentRegistry.emplace(name, ComponentFactory{
			[name](Entity* entity) -> Component* { return entity->addPendingComponent(name); }
		});
		Component::componentRegistry[name].addComponent(s_selectedEntity);
		releaseLock();
		return true;
	}

	void Editor::UpdateHierarchy()
	{
		ImGui::Begin("Hierarchy");
		Scene* scene = SceneManager::ActiveScene();
		if (scene != nullptr)
		{
            static bool nameError = false; // True if the user tries to create an entity with a name that is already used
 			static char newEntityName[128] = "newEntity";

			if (ImGui::Button("Create Entity"))
			{
			    nameError = false;
				std::strncpy(newEntityName, "newEntity", sizeof(newEntityName));
				newEntityName[sizeof(newEntityName) - 1] = '\0';
			    ImGui::OpenPopup("CreateEntity");
			}

			ImGui::SetNextWindowSize(ImVec2(187, 95), ImGuiCond_Always);
			if (ImGui::BeginPopupModal("CreateEntity",NULL, ImGuiWindowFlags_NoResize))
			{
    			if (Input::GetKeyDown(KeyCode::Escape_Key) || Input::GetMouseButtonDown(MouseCode::Mouse_Right))
    			{
    				ImGui::CloseCurrentPopup();
    			}
    		    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
                ImGui::SetNextItemWidth(-3.0f);
			    bool enterPressed = ImGui::InputText("##entityName", newEntityName, IM_ARRAYSIZE(newEntityName), ImGuiInputTextFlags_EnterReturnsTrue);
				ImGui::SetItemDefaultFocus();
				if (enterPressed)
				{
				    bool nameAlreadyUsed = SceneManager::ActiveScene()->getEntityByName(newEntityName)!=nullptr;
				    if (nameAlreadyUsed) nameError = true;
                    else
                    {
                        SceneManager::ActiveScene()->createEntity(newEntityName);
                        ImGui::CloseCurrentPopup();
                    };
				}
				if (nameError)
				{
					ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Name already used!");
				}
				ImGui::EndPopup();
			}
			ImGui::SameLine();
			if (s_selectedEntity != nullptr)
			{
				if (Input::GetKeyDown(KeyCode::Delete_Key))
				{
					s_selectedEntity->destroy();
					s_selectedEntity = nullptr;
				}
			}

			ImGui::Separator();

			std::list<Entity*> entities = scene->getEntities();
			for (Entity* entity : entities)
			{
				if (entity->transform()->m_parent) continue;
				DrawEntityFamily(entity);
			}
		}
		ImGui::End();
	}

	void Editor::DrawEntityFamily(Entity *entity)
	{
		std::list<Transform*> childrenTransform = entity->transform()->children();

		bool selected = (s_selectedEntity == entity);

		ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow |
                        	ImGuiTreeNodeFlags_OpenOnDoubleClick  |
                            ImGuiTreeNodeFlags_SpanAvailWidth;

		if (selected) flags |= ImGuiTreeNodeFlags_Selected;
		if (childrenTransform.empty()) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

		ImGui::PushID(entity->name().c_str());

		bool opened = ImGui::TreeNodeEx(entity->name().c_str(), flags);
		if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
		{
            s_selectedEntity = entity;
		    ImGui::OpenPopup("EntityOptions");
		}
		if (ImGui::BeginPopupContextItem("EntityOptions"))
		{
		    if (ImGui::Button("Delete"))
			{
			    std::cout << "Entity deleted: " << entity->name() << "\n";
				if (s_selectedEntity == entity) s_selectedEntity = nullptr;
				entity->destroy();
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
		if (ImGui::IsItemClicked()) s_selectedEntity = entity;

		if (opened && !childrenTransform.empty())
		{
			for (Transform* transform : childrenTransform)
			{
				DrawEntityFamily(transform->entity());
			}
			ImGui::TreePop();
		}
		ImGui::PopID();
	}

	std::unordered_map<std::type_index, SerializedMemberDrawer> Editor::s_inspectorDrawers =
	{
		{
			std::type_index(typeid(float)), [](const std::string& name, void* value, std::function<void()> callbackOnChange)
			{
			    DRAW_MEMBER_NAME(name);
				if (ImGui::DragFloat(labelCopy.c_str(), static_cast<float*>(value), 0.1f))
				{
				    if (callbackOnChange != nullptr) callbackOnChange();
				};
			}
		},
		{
			std::type_index(typeid(bool)), [](const std::string& name, void* value, std::function<void()> callbackOnChange)
			{
			    DRAW_MEMBER_NAME(name);
				if (ImGui::Checkbox(labelCopy.c_str(), static_cast<bool*>(value)))
				{
				    if (callbackOnChange != nullptr) callbackOnChange();
				}
			}
		},
		{
			std::type_index(typeid(glm::vec3)), [](const std::string& name, void* value, std::function<void()> callbackOnChange)
			{
				DRAW_MEMBER_NAME(name);
				if (ImGui::DragFloat3(labelCopy.c_str(), &static_cast<glm::vec3*>(value)->x, 0.1f))
				{
                    if (callbackOnChange != nullptr) callbackOnChange();
				}
			}
		},
		{
			std::type_index(typeid(std::string)), [](const std::string& name, void* value, std::function<void()> callbackOnChange)
			{
				DRAW_MEMBER_NAME(name);
				std::string* str = static_cast<std::string*>(value);

				static std::unordered_map<void*, std::array<char, 256>> buffers;

				auto& buffer = buffers[value];

				if (std::strcmp(buffer.data(), str->c_str()) != 0)
				{
    				std::strncpy(buffer.data(), str->c_str(), buffer.size());
    				buffer[sizeof(buffer)-1] = '\0';
				}
				if (ImGui::InputText(labelCopy.c_str(), buffer.data(), buffer.size(), ImGuiInputTextFlags_EnterReturnsTrue))
				{
				    *str = buffer.data();
					if (callbackOnChange != nullptr) callbackOnChange();
				}
			}
		},
		{
			std::type_index(typeid(unsigned int)), [](const std::string& name, void* value, std::function<void()> callbackOnChange)
			{
			    DRAW_MEMBER_NAME(name);
				if (ImGui::DragScalar(labelCopy.c_str(), ImGuiDataType_U32, value, 1.0f))
                {
                    if (callbackOnChange) callbackOnChange();
                }
			}
		}
	};

	void Editor::UpdateInspector()
	{
		ImGui::Begin("Inspector");

		if (NeedsComponentRecompile())
		{
			ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.15f, 1.0f),
				"New component files require a rebuild and application restart.");
			for (const std::string& componentName : s_pendingComponents)
				ImGui::BulletText("%s", componentName.c_str());
			ImGui::Separator();
		}

		if (s_showComponentRecompilePopup)
		{
			ImGui::OpenPopup("ComponentRecompileRequired");
			s_showComponentRecompilePopup = false;
		}
		if (ImGui::IsPopupOpen("ComponentRecompileRequired"))
		{
			ImGui::SetNextWindowSize(ImVec2(420.0f, 150.0f), ImGuiCond_Appearing);
			ImGui::SetNextWindowSizeConstraints(ImVec2(300.0f, 110.0f), ImVec2(900.0f, 600.0f));
		}
		if (ImGui::BeginPopupModal("ComponentRecompileRequired"))
		{
			ImGui::TextWrapped("Rebuild and restart the engine before entering Game Mode.");
			if (ImGui::Button("OK")) ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}

		if (s_selectedEntity == nullptr)
		{
			ImGui::End();
			return;
		}

		ImGui::SetWindowFontScale(1.5f);
		bool entityEnabled = s_selectedEntity->enabled();
        if (ImGui::Checkbox("##EntityEnabled", &entityEnabled))
        {
            s_selectedEntity->setEnabled(entityEnabled);
        }
        ImGui::SameLine();
		ImGui::Text(s_selectedEntity->name().c_str());
		ImGui::SetWindowFontScale(1.0f);
		ImGui::SameLine();

		DrawAddComponentButton();

		Scene* scene = SceneManager::ActiveScene();
		if (scene != nullptr)
		{
			for (Component* com : s_selectedEntity->getComponents())
			{
				ImGui::PushID(com->id());
				bool comEnabled = com->enabled();
                if (ImGui::Checkbox("##ComponentEnabled", &comEnabled))
                    com->setEnabled(comEnabled);
                ImGui::SameLine();
                if (!com->m_inspectorStateApplied)
                {
                    if (com->m_openedInInspector) std::cout << "This one was opened!\n";
                    ImGui::SetNextItemOpen(com->m_openedInInspector, ImGuiCond_Always);
                    com->m_inspectorStateApplied = true;
                }
				com->m_openedInInspector = ImGui::CollapsingHeader(com->name().c_str(), ImGuiTreeNodeFlags_AllowItemOverlap);
				ImGui::SameLine();
				if (ImGui::Button("-"))	com->destroy();
				if (com->m_openedInInspector)
				{
					com->drawSerializedMembers();
				}
				ImGui::PopID();
			}
		}
		ImGui::End();
	}

	void Editor::DrawAddComponentButton()
	{
		if (ImGui::Button("+"))
		{
			ImGui::OpenPopup("addComponent");
		}

		if (ImGui::BeginPopup("addComponent"))
		{
			ImGui::Text("Add a component:");
			ImGui::Separator();

			static char newComponentName[128] = "";
			static std::string creationError;
			if (ImGui::Button("Create component"))
			{
			    newComponentName[0] = '\0';
			    creationError.clear();
			    ImGui::OpenPopup("CreateNewComponent");
			}
			bool componentAdded = false;

			if (ImGui::BeginPopup("CreateNewComponent"))
			{
				if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
				bool enterPressed = ImGui::InputText("Name", newComponentName, IM_ARRAYSIZE(newComponentName), ImGuiInputTextFlags_EnterReturnsTrue);
			    const bool createClicked = ImGui::Button("Create");
				if (enterPressed || createClicked)
				{
					if (CreateComponent(newComponentName, creationError))
					{
						newComponentName[0] = '\0';
						creationError.clear();
						ImGui::CloseCurrentPopup();
						componentAdded = true;
					}
				}
				if (!creationError.empty())
					ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "%s", creationError.c_str());

				ImGui::EndPopup();
			}

			for (auto& [cmpName, factory] : Component::componentRegistry)
			{
				if (cmpName == "Transform" || cmpName == "Component") continue;
				if (ImGui::Selectable(cmpName.c_str()))
				{
					factory.addComponent(s_selectedEntity);
					componentAdded = true;
				}
			}
			if (componentAdded) ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}
	}

	void Editor::DrawMemberInInspector(const std::string& name, const std::type_index& type, void* value, std::function<void()> callbackOnChange)
	{
	    if (s_inspectorDrawers.find(type) != s_inspectorDrawers.end())	s_inspectorDrawers[type](name, value, callbackOnChange);
		else std::cerr << "Error: Couldn't find matching function in s_inspectorDrawers for a variable of type " << type.name() << " \n";
	}

	// EditorCamera& Editor::Camera() { return s_camera; }

	void Editor::UpdateSceneManager()
	{
		ImGui::Begin("Scenes");
		for (std::string sceneName : SceneManager::Scenes())
		{
		    ImGui::PushID(sceneName.c_str());

			bool isSelected = sceneName == SceneManager::ActiveScene()->name();

		    ImGui::Selectable(sceneName.c_str(), isSelected);
			if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
			{
				SceneManager::EnqueueSceneChange(sceneName, true);
			}
			else if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
			{
			    ImGui::OpenPopup("SceneOptions");
			}
			if (ImGui::BeginPopupContextItem("SceneOptions"))
			{
			    if (ImGui::Button("Delete"))
				{
					SceneManager::EnqueSceneDeletion(sceneName);
					s_selectedEntity = nullptr;
					ImGui::CloseCurrentPopup();
				}
				ImGui::EndPopup();
			}
			ImGui::PopID();
		}
		DrawCreateSceneButton();
	}

	void Editor::UpdateViewport(FrameBuffer* fb, const char* windowName, bool editorCamera)
	{
    	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0, 0 });
        ImGui::Begin(windowName);

        ImVec2 viewportPanelSize = ImGui::GetContentRegionAvail();
        if (viewportPanelSize.x<=0) viewportPanelSize.x = 1.0;
        if (viewportPanelSize.y<=0) viewportPanelSize.y = 1.0;
        float aspectRatio = viewportPanelSize.x / viewportPanelSize.y;

        if (editorCamera)
        {
            if (Camera().aspectRatio()!=aspectRatio) Camera().setAspectRatio(aspectRatio);
        }
        else if (SceneManager::ActiveScene())
        {
            if (!GameCamera::GetMainCamera()) std::cout << "Error: There is no GameCamera!\n";
            else if (GameCamera::GetMainCamera()->aspectRatio()!=aspectRatio)
            {
                for (Entity* entity : SceneManager::ActiveScene()->getEntities())
                {
                    for (GameCamera* cameraCmp : entity->getComponentsOfType<GameCamera>())
                    {
                        cameraCmp->setAspectRatio(aspectRatio);
                    }
                }
            }
        }

        const ImVec2 framebufferScale = ImGui::GetIO().DisplayFramebufferScale;
        const int framebufferWidth = std::max(1, static_cast<int>(std::lround(viewportPanelSize.x * framebufferScale.x)));
        const int framebufferHeight = std::max(1, static_cast<int>(std::lround(viewportPanelSize.y * framebufferScale.y)));
        if (fb->width() != framebufferWidth || fb->height() != framebufferHeight)
        {
            fb->rescale(framebufferWidth, framebufferHeight);
        }

        unsigned int textureID = fb->texture();
        ImGui::Image(reinterpret_cast<void*>(static_cast<intptr_t>(textureID)),
                    viewportPanelSize,
                    ImVec2{ 0, 1 }, ImVec2{ 1, 0 });

        ImGui::End();
        ImGui::PopStyleVar();
	}

	void Editor::UpdateCameraTransform()
	{
	    s_camera.updateCameraTransform();
	}
	void Editor::SetCameraTransform(CameraTransform cameraTransform)
	{
	    s_camera.setTransform(cameraTransform);
	}

	void Editor::DrawCreateSceneButton()
	{
		static bool nameError = false; // True if the user tries to create a scene with a name that is already used
		static char newSceneName[128] = "newScene";
		if (ImGui::Button("+\n"))
		{
			nameError = false;
			std::strncpy(newSceneName, "newScene", sizeof(newSceneName));
			newSceneName[sizeof(newSceneName) - 1] = '\0';
			ImGui::OpenPopup("CreateNewScene");
		}
		if (ImGui::BeginPopupModal("CreateNewScene"))
		{
			if (Input::GetKeyDown(KeyCode::Escape_Key) || Input::GetMouseButtonDown(MouseCode::Mouse_Right))
			{
				ImGui::CloseCurrentPopup();
			}
		    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();

			ImGui::Text("Insert scene's name:");
			bool enterPressed = ImGui::InputText("##sceneName", newSceneName, IM_ARRAYSIZE(newSceneName), ImGuiInputTextFlags_EnterReturnsTrue);

			ImGui::Separator();

			if (enterPressed)
			{
				if (SceneManager::CheckIfSceneAlreadyExists(newSceneName))
				{
					nameError = true;
				}
				else
				{
					if (SceneManager::Scenes().size()>0) SaveSystem::SaveCurrentScene();
					SceneSPtr newScene = SceneManager::CreateDefaultScene(newSceneName);
					SaveSystem::SaveScene(newScene.get());
					SceneManager::UpdateScenes();
					SceneManager::EnqueueSceneChange(newScene->name(), true);
					std::cout << "Scene created\n";
					ImGui::CloseCurrentPopup();
				}
			}
			if (nameError)
			{
				ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Name already used!");
			}
			ImGui::SetItemDefaultFocus();
			ImGui::SameLine();
			ImGui::EndPopup();
		}
		ImGui::End();
	}
}
