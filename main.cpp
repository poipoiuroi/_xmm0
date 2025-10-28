#include "include.h"
#include <windowsx.h>

bool g_has_focus = true;
bool g_is_visible = true;
bool sw_occluded = false;
UINT client_width = 0, client_height = 0;
UINT resize_width = 0, resize_height = 0;

constexpr UINT TITLE_BAR_HEIGHT = 17;
constexpr UINT RESIZE_BORDER_WIDTH = 5;
constexpr UINT MIN_WIDTH = 350, MIN_HEIGHT = 350, MAX_WIDTH = 0, MAX_HEIGHT = 0;

bool CreateRenderTarget()
{
	xmcore->main_rtv.Reset();

	if (!xmcore->swap_chain)
		return false;

	ComPtr<ID3D11Texture2D> backBuffer;
	HRESULT hr = xmcore->swap_chain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
	if (FAILED(hr) || !backBuffer)
		return false;

	hr = xmcore->device->CreateRenderTargetView(backBuffer.Get(), nullptr, &xmcore->main_rtv);
	if (FAILED(hr) || !xmcore->main_rtv)
	{
		xmcore->main_rtv.Reset();
		return false;
	}

	return true;
}

bool CreateDeviceAndSwapChain(HWND hWnd)
{
	DXGI_SWAP_CHAIN_DESC sd{};
	sd.BufferCount = 2;
	sd.BufferDesc.Width = 0;
	sd.BufferDesc.Height = 0;
	sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferDesc.RefreshRate.Numerator = 0;
	sd.BufferDesc.RefreshRate.Denominator = 0;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow = hWnd;
	sd.SampleDesc.Count = 1;
	sd.SampleDesc.Quality = 0;
	sd.Windowed = TRUE;
	sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
	sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

	D3D_FEATURE_LEVEL featureLevel;
	const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};

	HRESULT hr = D3D11CreateDeviceAndSwapChain(
		nullptr,
		D3D_DRIVER_TYPE_HARDWARE,
		nullptr,
		0,
		levels,
		ARRAYSIZE(levels),
		D3D11_SDK_VERSION,
		&sd,
		&xmcore->swap_chain,
		&xmcore->device,
		&featureLevel,
		&xmcore->context);

	if (FAILED(hr))
		return false;

	ComPtr<ID3D11Texture2D> backBuffer;
	hr = xmcore->swap_chain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
	if (FAILED(hr) || !backBuffer)
		return false;

	D3D11_TEXTURE2D_DESC desc{};
	backBuffer->GetDesc(&desc);
	client_width = desc.Width;
	client_height = desc.Height;
	return true;
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
		return true;

	switch (msg)
	{
	case WM_ACTIVATE:
		g_has_focus = (LOWORD(wParam) != WA_INACTIVE);
		return 0;
	case WM_SHOWWINDOW:
		g_is_visible = (wParam == TRUE);
		return 0;
	case WM_SETCURSOR:
	{
		if (LOWORD(lParam) == HTCLIENT)
		{
			SetCursor(LoadCursor(nullptr, IDC_ARROW));
			return TRUE;
		}
		break;
	}
	case WM_NCHITTEST:
	{
		POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
		POINT cpt = pt; ScreenToClient(hWnd, &cpt);
		RECT rc; GetClientRect(hWnd, &rc);
		const int w = rc.right, h = rc.bottom;
		if (cpt.x < (int)RESIZE_BORDER_WIDTH && cpt.y < (int)RESIZE_BORDER_WIDTH) return HTTOPLEFT;
		if (cpt.x > w - (int)RESIZE_BORDER_WIDTH && cpt.y < (int)RESIZE_BORDER_WIDTH) return HTTOPRIGHT;
		if (cpt.x < (int)RESIZE_BORDER_WIDTH && cpt.y > h - (int)RESIZE_BORDER_WIDTH) return HTBOTTOMLEFT;
		if (cpt.x > w - (int)RESIZE_BORDER_WIDTH && cpt.y > h - (int)RESIZE_BORDER_WIDTH) return HTBOTTOMRIGHT;
		if (cpt.x < (int)RESIZE_BORDER_WIDTH) return HTLEFT;
		if (cpt.x > w - (int)RESIZE_BORDER_WIDTH) return HTRIGHT;
		if (cpt.y < (int)RESIZE_BORDER_WIDTH) return HTTOP;
		if (cpt.y > h - (int)RESIZE_BORDER_WIDTH) return HTBOTTOM;
		if (cpt.y < (int)TITLE_BAR_HEIGHT)
		{
			if (cpt.x >= w - 20 && cpt.x <= w - 5 && cpt.y >= 5 && cpt.y <= 20)
			{
				return HTCLIENT;
			}
			return HTCAPTION;
		}
		return HTCLIENT;
	}
	case WM_GETMINMAXINFO:
	{
		auto mmi = reinterpret_cast<MINMAXINFO*>(lParam);
		if (mmi)
		{
			mmi->ptMinTrackSize.x = static_cast<LONG>(MIN_WIDTH);
			mmi->ptMinTrackSize.y = static_cast<LONG>(MIN_HEIGHT);
			if (MAX_WIDTH) mmi->ptMaxTrackSize.x = static_cast<LONG>(MAX_WIDTH);
			if (MAX_HEIGHT) mmi->ptMaxTrackSize.y = static_cast<LONG>(MAX_HEIGHT);
		}
		return 0;
	}
	case WM_SIZE:
		if (xmcore && xmcore->device && wParam != SIZE_MINIMIZED)
		{
			resize_width = LOWORD(lParam);
			resize_height = HIWORD(lParam);
			xmcore->width = static_cast<float>(resize_width);
			xmcore->height = static_cast<float>(resize_height);
		}
		return 0;
	case WM_CLOSE:
		DestroyWindow(hWnd);
		return 0;

	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;

	case WM_SYSCOMMAND:
		if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
		break;
	default:
		break;
	}
	return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void ApplyTheme()
{
	ImGuiStyle& style = ImGui::GetStyle();
	style.GrabMinSize = 20;
	style.FramePadding.y += 2.0f;
	style.WindowTitleAlign = ImVec2(0.50f, 0.50f);
	style.WindowRounding = 5.0f;
	style.FrameRounding = 2.0f;
	style.FrameBorderSize = 1.0f;

	style.Colors[ImGuiCol_Border] = ImVec4(0.f, 255.f, 255.f, 255.f);
	style.Colors[ImGuiCol_Text] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.00f, 0.40f, 0.41f, 1.00f);
	style.Colors[ImGuiCol_Border] = ImVec4(0.00f, 1.00f, 1.00f, 0.65f);
	style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
	style.Colors[ImGuiCol_FrameBg] = ImVec4(0.44f, 0.80f, 0.80f, 0.1f);
	style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.44f, 0.80f, 0.80f, 0.27f);
	style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.44f, 0.81f, 0.86f, 0.66f);
	style.Colors[ImGuiCol_TitleBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.89f);
	style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.00f, 0.00f, 0.00f, 0.89f);
	style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.03, 0.04, 0.05, 1);
	style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.20f);
	style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.22f, 0.29f, 0.30f, 0.71f);
	style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.00f, 1.00f, 1.00f, 0.44f);
	style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.74f);
	style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_CheckMark] = ImVec4(0.00f, 1.00f, 1.00f, 0.68f);
	style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.00f, 1.00f, 1.00f, 0.36f);
	style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.76f);
	style.Colors[ImGuiCol_Button] = ImVec4(0.00f, 0.65f, 0.65f, 0.06f);
	style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.01f, 1.00f, 1.00f, 0.23f);
	style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.32f);
	style.Colors[ImGuiCol_Header] = ImVec4(0.00f, 1.00f, 1.00f, 0.33f);
	style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.42f);
	style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.00f, 1.00f, 1.00f, 0.54f);
	style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.00f, 1.00f, 1.00f, 0.54f);
	style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.74f);
	style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_PlotLines] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.00f, 1.00f, 1.00f, 0.22f);
	style.Colors[ImGuiCol_WindowBg] = ImVec4(0.03, 0.04, 0.05, 1);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int)
{
	xmcore = std::make_unique<core_t>();
	if (!xmcore)
		return 1;

	WNDCLASSW wc{};
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = L"CustomWindowClass";
	wc.hbrBackground = nullptr;

	if (!RegisterClassW(&wc))
		return 1;

	int initial_w = static_cast<int>(xmcore->width);
	int initial_h = static_cast<int>(xmcore->height);

	xmcore->hwnd = CreateWindowExW(0, wc.lpszClassName, L"Window", WS_POPUP, 200, 200, initial_w, initial_h, nullptr, nullptr, wc.hInstance, nullptr);
	if (!xmcore->hwnd)
	{
		UnregisterClassW(wc.lpszClassName, wc.hInstance);
		return 1;
	}

	if (!CreateDeviceAndSwapChain(xmcore->hwnd))
	{
		DestroyWindow(xmcore->hwnd);
		UnregisterClassW(wc.lpszClassName, wc.hInstance);
		return 3;
	}

	if (!CreateRenderTarget())
	{
		xmcore->swap_chain.Reset();
		xmcore->device.Reset();
		xmcore->context.Reset();
		DestroyWindow(xmcore->hwnd);
		UnregisterClassW(wc.lpszClassName, wc.hInstance);
		return 4;
	}

	D3D11_VIEWPORT vp{};
	vp.Width = static_cast<float>(client_width);
	vp.Height = static_cast<float>(client_height);
	vp.MaxDepth = 1.f;
	xmcore->context->RSSetViewports(1, &vp);

	ShowWindow(xmcore->hwnd, TRUE);
	UpdateWindow(xmcore->hwnd);

	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = nullptr;

	ApplyTheme();
	ImGui_ImplWin32_Init(xmcore->hwnd);
	ImGui_ImplDX11_Init(xmcore->device.Get(), xmcore->context.Get());

	constexpr FLOAT clear_color[4] = {0.f, 0.f, 0.f, 1.f};
	MSG msg{};
	while (xmcore->working)
	{
		while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
			{
				if (xmcore) xmcore->working = false;
				break;
			}
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}


		if (!xmcore->working) break;

		if (resize_width != 0 && resize_height != 0)
		{
			xmcore->main_rtv.Reset();
			HRESULT hr = xmcore->swap_chain->ResizeBuffers(0, resize_width, resize_height, DXGI_FORMAT_UNKNOWN, 0);
			if (FAILED(hr))
			{
				resize_width = resize_height = 0;
			}
			else
			{
				CreateRenderTarget();
				client_width = resize_width; client_height = resize_height;
				resize_width = resize_height = 0;
				D3D11_VIEWPORT vp2{};
				vp2.Width = static_cast<float>(client_width);
				vp2.Height = static_cast<float>(client_height);
				vp2.MaxDepth = 1.f;
				xmcore->context->RSSetViewports(1, &vp2);
			}
		}

		if (sw_occluded)
		{
			if (xmcore->swap_chain && xmcore->swap_chain->Present(0, DXGI_PRESENT_TEST) == S_OK)
			{
				sw_occluded = false;
			}
			else
			{
				Sleep(10);
				continue;
			}
		}

		if (g_has_focus && g_is_visible && !sw_occluded)
		{
			if (!xmcore->context || !xmcore->main_rtv)
			{
				Sleep(10);
				continue;
			}

			ID3D11RenderTargetView* rtv = xmcore->main_rtv.Get();
			xmcore->context->OMSetRenderTargets(1, &rtv, nullptr);
			xmcore->context->ClearRenderTargetView(rtv, clear_color);

			ImGui_ImplDX11_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();
			xmcore->main_core();
			ImGui::Render();
			ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

			HRESULT hr = xmcore->swap_chain->Present(4, 0);
			if (hr == DXGI_STATUS_OCCLUDED) sw_occluded = true;
		}
		else
		{
			Sleep(50);
		}
	}

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	xmcore->main_rtv.Reset();
	xmcore->swap_chain.Reset();
	xmcore->device.Reset();
	xmcore->context.Reset();

	if (xmcore->hwnd) DestroyWindow(xmcore->hwnd);
	UnregisterClassW(wc.lpszClassName, wc.hInstance);

	xmcore.reset();

	return 0;
}