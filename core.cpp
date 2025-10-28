#include "include.h"
#include "imgui/imgui_stdlib.h"

void tab1()
{
	ImGui::SetCursorPos({xmcore->width - 90.0f, xmcore->height - 30.0f});
	if (ImGui::Button("$", {20.0f, 20.0f}))
		xmcore->cfg.keyh = !xmcore->cfg.keyh;

	ImGui::PushItemWidth(xmcore->width - 100.0f);
	ImGui::SetCursorPos(ImVec2(10.0f, 30.0f));
	ImGui::InputText("##98127354", &xmcore->cfg.key, ImGuiInputTextFlags_CharsNoBlank | (xmcore->cfg.keyh ? ImGuiInputTextFlags_Password : 0));
	ImGui::PopItemWidth();

	ImGui::PushItemWidth(70.0f);
	ImGui::SetCursorPos({xmcore->width - 80.0f, 30.0f});

	ImGui::PushItemWidth((xmcore->width + 70.f) - xmcore->width);
	ImGui::SetCursorPos({xmcore->width - 80.f, 30.f});
	if (ImGui::BeginCombo("##23879465", xmcore->cfg.items[xmcore->cfg.crypt_mode], ImGuiComboFlags_NoArrowButton))
	{
		constexpr int ssize = ARRAYSIZE(xmcore->cfg.items);;
		for (int n = 0; n < ssize; n++)
		{
			bool is_selected = (xmcore->cfg.crypt_mode == n);
			if (ImGui::Selectable(xmcore->cfg.items[n], is_selected)) xmcore->cfg.crypt_mode = n;
			if (is_selected) ImGui::SetItemDefaultFocus();
		}
		ImGui::EndCombo();
	}
	ImGui::PopItemWidth();

	const float height1 = xmcore->height - (xmcore->height / 2.0f) - 55.0f;
	const float height2 = height1;

	ImGui::SetCursorPos({10.0f, 60.0f});
	ImGui::InputTextMultiline("##45723421", &xmcore->cfg.input_data, ImVec2(xmcore->width - 20.0f, height1));

	ImGui::SetCursorPos({10.0f, height2 + 70.0f});
	ImGui::InputTextMultiline("##32467234", &xmcore->cfg.output_data, ImVec2(xmcore->width - 20.0f, height2), ImGuiInputTextFlags_ReadOnly);

	ImGui::SetCursorPos({10.0f, xmcore->height - 30.0f});
	if (ImGui::Button("encrypt", ImVec2(60.0f, 20.0f)))
		meth::string_enc_dec(true);

	ImGui::SetCursorPos({80.0f, xmcore->height - 30.0f});
	if (ImGui::Button("decrypt", ImVec2(60.0f, 20.0f)))
		meth::string_enc_dec(false);

	ImGui::SetCursorPos({150.0f, xmcore->height - 31.0f});
	ImGui::Checkbox("inline", &xmcore->cfg.single_line);
}

void tab2()
{
	const ImVec2 button_size(70.0f, 20.0f);
	constexpr int buttons_per_row = 2;
	const float spacing = 10.0f;
	const float button_row_width = button_size.x * buttons_per_row + spacing * (buttons_per_row - 1);
	float start_x = (xmcore->width - button_row_width) * 0.5f;
	float start_y = 30.0f;

	ImGui::SetCursorPos(ImVec2(start_x, start_y));
	if (ImGui::Button("encrypt", button_size))
		meth::file_enc_dec(true);

	ImGui::SetCursorPos(ImVec2(start_x + button_size.x + spacing, start_y));
	if (ImGui::Button("decrypt", button_size))
		meth::file_enc_dec(false);

	start_y += button_size.y + spacing;
	ImGui::SetCursorPos(ImVec2(start_x, start_y));
	if (ImGui::Button("pick-file", button_size))
		meth::pick_file(xmcore->cfg.file_path);

	ImGui::SetCursorPos(ImVec2(start_x + button_size.x + spacing, start_y));
	if (ImGui::Button("pick-dir", button_size))
		meth::pick_dir(xmcore->cfg.dir_path);

	start_y += button_size.y + spacing;
	ImGui::SetCursorPos(ImVec2(start_x, start_y));
	if (ImGui::Button("split", button_size))
		meth::split_file();

	ImGui::SetCursorPos(ImVec2(start_x + button_size.x + spacing, start_y));
	if (ImGui::Button("merge", button_size))
		meth::merge_parts();

	start_y += button_size.y + spacing;
	ImGui::PushItemWidth(150.0f);
	ImGui::SetCursorPos({(xmcore->width - 150.0f) * 0.5f, start_y});
	ImGui::SliderInt("##62345234", &xmcore->cfg.split_num, 2, 255);
	ImGui::PopItemWidth();

	start_y += button_size.y + spacing * 3;
	ImGui::SetCursorPos({10.0f, start_y});
	ImGui::PushItemWidth(xmcore->width - 20.0f);
	ImGui::InputText("##723434", &xmcore->cfg.sha512_hash, ImGuiInputTextFlags_ReadOnly);
	ImGui::PopItemWidth();

	start_y += button_size.y + spacing;
	ImGui::SetCursorPos(ImVec2(start_x + ((button_size.x + spacing) / 2), start_y));
	if (ImGui::Button("sha512", button_size))
	{
		if (!xmcore->cfg.file_path.empty())
		{
			auto hash = meth::sha512_file(xmcore->cfg.file_path);
			xmcore->cfg.sha512_hash = cryptor::to_hex(hash);
		}
	}
}

void tab3()
{
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2, 2));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 2));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 2.0f);

	ImGui::SetCursorPos({10.0f, 30.0f});
	ImGui::Checkbox("lower", &xmcore->cfg.use_lower);
	ImGui::SameLine(0.f, 10.f);
	ImGui::Checkbox("upper", &xmcore->cfg.use_upper);
	ImGui::SameLine(0.f, 10.f);
	ImGui::Checkbox("digits", &xmcore->cfg.use_digits);
	ImGui::SameLine(0.f, 10.f);
	ImGui::Checkbox("symbs", &xmcore->cfg.use_symbols);

	ImGui::PopStyleVar(4);

	ImGui::SetCursorPos({10.0f, 60.0f});
	ImGui::PushItemWidth(150.0f);
	ImGui::SliderInt("Length", &xmcore->cfg.passlength, 4, 128, "%d chars");
	ImGui::PopItemWidth();

	ImGui::SetCursorPos({10.0f, 90.0f});
	ImGui::PushItemWidth(150.0f);
	ImGui::SliderFloat("Symbol ratio", &xmcore->cfg.symbol_ratio_target, 0.01f, 0.5f, "%.2f");
	ImGui::PopItemWidth();

	ImGui::SetCursorPos({10.0f, 120.0f});
	if (ImGui::Button("Generate passwords", ImVec2(150.0f, 0.0f)))
	{
		xmcore->cfg.passwds.clear();
		xmcore->cfg.passwds.reserve(9);
		for (int i = 0; i < 9; ++i)
		{
			xmcore->cfg.passwds.push_back(meth::generate_password(static_cast<size_t>(xmcore->cfg.passlength)));
		}
	}

	std::string combined;
	combined.reserve(xmcore->cfg.passwds.size() * (static_cast<size_t>(xmcore->cfg.passlength) + 2));
	for (const auto& pw : xmcore->cfg.passwds)
	{
		combined.append(pw);
		combined.push_back('\n');
	}

	ImGui::SetCursorPos({10.0f, 150.0f});
	ImGui::InputTextMultiline("##587245623", &combined, ImVec2(xmcore->width - 20.0f, xmcore->height - 190.0f), ImGuiInputTextFlags_ReadOnly);
}

void core_t::main_core()
{
	ImGui::SetNextWindowPos({0.0f, 0.0f}, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize({xmcore->width, xmcore->height});

	ImGuiStyle& style = ImGui::GetStyle();
	style.FrameBorderSize = 0.0f;
	ImGui::Begin("xmm0", &xmcore->working, 256 | 32 | 4 | 2);
	style.FrameBorderSize = 1.0f;

	ImGui::SetCursorPos({xmcore->width - 30.0f, xmcore->height - 30.0f});
	if (ImGui::Button("?", ImVec2(20.0f, 20.0f)))
		xmcore->cfg.ctab = (xmcore->cfg.ctab % 3) + 1;

	ImGui::SetCursorPos({xmcore->width - 60.0f, xmcore->height - 30.0f});
	if (ImGui::Button("&", ImVec2(20.0f, 20.0f)))
		meth::clear_all();

	constexpr void (*tabs[])(void) = {nullptr, tab1, tab2, tab3};

	const int ctab = xmcore->cfg.ctab;
	if (ctab >= 1 && ctab <= 3)
		tabs[ctab]();

	ImGui::End();
}