#include "bluex_imgui.h"

#include <imgui.h>
#include <backends/imgui_impl_opengl3.h>
#include <backends/imgui_impl_sdl2.h>

#include <atomic>
#include <deque>
#include <mutex>

namespace
{
std::mutex g_EventMutex;
std::deque<SDL_Event> g_Events;
std::atomic_bool g_Open{false};
std::atomic_bool g_CaptureInput{false};
bool g_Initialized = false;
bool g_PreviousRelativeMouseMode = false;
int g_PreviousCursorState = SDL_ENABLE;

void ApplyBlueXStyle()
{
	ImGui::StyleColorsDark();
	ImGuiStyle &Style = ImGui::GetStyle();
	Style.WindowRounding = 8.0f;
	Style.FrameRounding = 5.0f;
	Style.PopupRounding = 6.0f;
	Style.ScrollbarRounding = 8.0f;
	Style.GrabRounding = 5.0f;
	Style.WindowBorderSize = 1.0f;
	Style.Colors[ImGuiCol_WindowBg] = ImVec4(0.025f, 0.035f, 0.065f, 0.97f);
	Style.Colors[ImGuiCol_ChildBg] = ImVec4(0.035f, 0.050f, 0.085f, 1.0f);
	Style.Colors[ImGuiCol_Border] = ImVec4(0.08f, 0.28f, 0.55f, 0.8f);
	Style.Colors[ImGuiCol_FrameBg] = ImVec4(0.055f, 0.085f, 0.14f, 1.0f);
	Style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.06f, 0.25f, 0.48f, 1.0f);
	Style.Colors[ImGuiCol_Button] = ImVec4(0.035f, 0.20f, 0.40f, 1.0f);
	Style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.04f, 0.38f, 0.72f, 1.0f);
	Style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.02f, 0.48f, 0.88f, 1.0f);
	Style.Colors[ImGuiCol_Header] = ImVec4(0.025f, 0.24f, 0.46f, 0.85f);
	Style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.035f, 0.34f, 0.62f, 1.0f);
	Style.Colors[ImGuiCol_CheckMark] = ImVec4(0.12f, 0.62f, 1.0f, 1.0f);
	Style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.08f, 0.48f, 0.88f, 1.0f);
	Style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.20f, 0.68f, 1.0f, 1.0f);
}

void Initialize(SDL_Window *pWindow)
{
	if(g_Initialized || !pWindow)
		return;
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ApplyBlueXStyle();
	if(!ImGui_ImplSDL2_InitForOpenGL(pWindow, SDL_GL_GetCurrentContext()))
	{
		ImGui::DestroyContext();
		return;
	}
	if(!ImGui_ImplOpenGL3_Init("#version 330"))
	{
		ImGui_ImplSDL2_Shutdown();
		ImGui::DestroyContext();
		return;
	}
	g_Initialized = true;
}
}

bool BlueXImGui_HandleEvent(const SDL_Event &Event)
{
	if(Event.type == SDL_KEYDOWN && Event.key.repeat == 0 && Event.key.keysym.scancode == SDL_SCANCODE_INSERT)
	{
		const bool Open = !g_Open.load();
		g_Open.store(Open);
		g_CaptureInput.store(Open);
		if(Open)
		{
			g_PreviousRelativeMouseMode = SDL_GetRelativeMouseMode() == SDL_TRUE;
			g_PreviousCursorState = SDL_ShowCursor(SDL_QUERY);
			SDL_SetRelativeMouseMode(SDL_FALSE);
			SDL_ShowCursor(SDL_ENABLE);
		}
		else
		{
			SDL_SetRelativeMouseMode(g_PreviousRelativeMouseMode ? SDL_TRUE : SDL_FALSE);
			SDL_ShowCursor(g_PreviousCursorState);
		}
		return true;
	}
	if(!g_Open.load())
		return false;
	bool Capture = false;
	switch(Event.type)
	{
	case SDL_KEYDOWN:
	case SDL_KEYUP:
	case SDL_TEXTINPUT:
	case SDL_TEXTEDITING:
	case SDL_MOUSEMOTION:
	case SDL_MOUSEBUTTONDOWN:
	case SDL_MOUSEBUTTONUP:
	case SDL_MOUSEWHEEL:
	case SDL_FINGERDOWN:
	case SDL_FINGERUP:
	case SDL_FINGERMOTION:
		Capture = true;
		break;
	case SDL_WINDOWEVENT:
		break;
	default:
		return false;
	}
#if SDL_VERSION_ATLEAST(2, 0, 22)
	if(Event.type == SDL_TEXTEDITING_EXT)
		return false;
#endif
	{
		std::lock_guard<std::mutex> Lock(g_EventMutex);
		if(g_Events.size() < 512)
			g_Events.push_back(Event);
	}
	return Capture && g_CaptureInput.load();
}

void BlueXImGui_Render(SDL_Window *pWindow)
{
	if(!g_Open.load())
	{
		g_CaptureInput.store(false);
		return;
	}
	Initialize(pWindow);
	if(!g_Initialized)
		return;
	{
		std::deque<SDL_Event> Events;
		{
			std::lock_guard<std::mutex> Lock(g_EventMutex);
			Events.swap(g_Events);
		}
		for(const SDL_Event &Event : Events)
			ImGui_ImplSDL2_ProcessEvent(&Event);
	}
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplSDL2_NewFrame();
	ImGui::NewFrame();
	ImGui::SetNextWindowSize(ImVec2(540.0f, 370.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(36.0f, 48.0f), ImGuiCond_FirstUseEver);
	if(ImGui::Begin("BLUEX  |  CLIENT PANEL", nullptr, ImGuiWindowFlags_NoCollapse))
	{
		ImGui::TextColored(ImVec4(0.12f, 0.62f, 1.0f, 1.0f), "NEON BLUE  /  DDNET CLIENT");
		ImGui::Separator();
		if(ImGui::BeginTabBar("##bluex_tabs"))
		{
			if(ImGui::BeginTabItem("Overview"))
			{
				ImGui::Spacing();
				ImGui::TextUnformatted("BlueX interface is active.");
				ImGui::TextDisabled("Visual client settings only.");
				ImGui::BulletText("Dear ImGui + SDL2 + OpenGL3");
				ImGui::BulletText("Dark navy theme with neon-blue accents");
				ImGui::BulletText("Press INSERT to close this panel");
				ImGui::EndTabItem();
			}
			if(ImGui::BeginTabItem("Appearance"))
			{
				static float Accent[3] = {0.12f, 0.62f, 1.0f};
				ImGui::TextUnformatted("Accent preview");
				ImGui::ColorEdit3("Accent color", Accent);
				ImGui::TextColored(ImVec4(Accent[0], Accent[1], Accent[2], 1.0f), "BLUEX  /  NEON INTERFACE");
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}
	}
	ImGui::End();
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	const ImGuiIO &IO = ImGui::GetIO();
	g_CaptureInput.store(IO.WantCaptureMouse || IO.WantCaptureKeyboard || g_Open.load());
}

void BlueXImGui_Shutdown()
{
	if(g_Initialized)
	{
		ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplSDL2_Shutdown();
		ImGui::DestroyContext();
		g_Initialized = false;
	}
	std::lock_guard<std::mutex> Lock(g_EventMutex);
	g_Events.clear();
}
