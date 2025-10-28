#pragma once
#include "include.h"

using namespace Microsoft::WRL;

struct core_t
{
	ComPtr<IDXGISwapChain> swap_chain;
	ComPtr<ID3D11Device> device;
	ComPtr<ID3D11DeviceContext> context;
	ComPtr<ID3D11RenderTargetView> main_rtv;

	HWND hwnd = 0;
	float width = 351.f;
	float height = 351.f;
	bool working = true;

	struct
	{
		int ctab = 1;

		int crypt_mode = 0;
		bool single_line = true;
		bool keyh = true;
		std::string key;
		std::string input_data;
		std::string output_data;
		std::string sha512_hash;

		std::wstring file_path;
		std::wstring dir_path;
		int split_num = 8;

		int passlength = 20;
		bool use_upper = true;
		bool use_lower = true;
		bool use_digits = true;
		bool use_symbols = true;
		float symbol_ratio_target = 0.15;

		std::vector<std::string> passwds;

		const char* items[3] = {"aes-256", "base64", "sha512"};
	} cfg;

	void main_core();
};

inline std::unique_ptr<core_t> xmcore;