#pragma once
#include "include.h"
#include <Shobjidl.h>
#include <comdef.h>

namespace fs = std::filesystem;

namespace meth
{
	inline void clear_all() noexcept
	{
		xmcore->cfg.input_data.clear();
		xmcore->cfg.output_data.clear();
		xmcore->cfg.file_path.clear();
		xmcore->cfg.dir_path.clear();
		xmcore->cfg.passwds.clear();
		xmcore->cfg.sha512_hash.clear();
	}

	inline void pick_dir(std::wstring& fp) noexcept
	{
		HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
		const bool need_uninit = SUCCEEDED(hr);

		IFileOpenDialog* pFolderDlg = nullptr;
		hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pFolderDlg));
		if (SUCCEEDED(hr) && pFolderDlg)
		{
			FILEOPENDIALOGOPTIONS opts = 0;
			if (SUCCEEDED(pFolderDlg->GetOptions(&opts)))
			{
				opts |= FOS_PICKFOLDERS | FOS_PATHMUSTEXIST | FOS_FORCEFILESYSTEM;
				pFolderDlg->SetOptions(opts);
			}

			if (!fp.empty())
			{
				IShellItem* psiStart = nullptr;
				if (SUCCEEDED(SHCreateItemFromParsingName(fp.c_str(), nullptr, IID_PPV_ARGS(&psiStart))))
				{
					pFolderDlg->SetFolder(psiStart);
					psiStart->Release();
				}
			}

			if (SUCCEEDED(pFolderDlg->Show(nullptr)))
			{
				IShellItem* pItem = nullptr;
				if (SUCCEEDED(pFolderDlg->GetResult(&pItem)) && pItem)
				{
					PWSTR pszPath = nullptr;
					if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath)
					{
						fp.assign(pszPath);
						CoTaskMemFree(pszPath);
					}
					pItem->Release();
				}
			}
			pFolderDlg->Release();
		}

		if (need_uninit)
			CoUninitialize();
	}

	inline void pick_file(std::wstring& fp) noexcept
	{
		WCHAR s[MAX_PATH * 4] = {0};
		OPENFILENAMEW ofn = {0};
		ofn.lStructSize = sizeof(ofn);
		ofn.hwndOwner = nullptr;
		ofn.lpstrFile = s;
		ofn.nMaxFile = static_cast<DWORD>(std::size(s));
		ofn.lpstrFilter = L"All Files (*.*)\0*.*\0";
		ofn.nFilterIndex = 1;
		ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER;

		if (GetOpenFileNameW(&ofn))
		{
			fp.clear();
			fp.assign(s);
		}
	}

	inline std::string generate_password(size_t length) noexcept
	{
		constexpr std::string_view UPPER = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
		constexpr std::string_view LOWER = "abcdefghijklmnopqrstuvwxyz";
		constexpr std::string_view DIGITS = "0123456789";
		constexpr std::string_view SYMBOLS = "!@#$%^&*()-_=+[]{};:,.<>?/|~";
		constexpr std::string_view AMBIGUOUS = R"(O0Il1|`'"/\[]{}()<>)";

		if (length == 0) return {};

		auto exclude_ambiguous_fn = [&](std::string_view src) -> std::string
			{
				std::string out;
				out.reserve(src.size());
				for (char ch : src)
					if (AMBIGUOUS.find(ch) == std::string_view::npos)
						out.push_back(ch);
				return out;
			};

		auto rand_uniform = [&](uint64_t n) -> uint64_t
			{
				if (n <= 1) return 0;
				constexpr uint64_t maxv = std::numeric_limits<uint64_t>::max();
				const uint64_t limit = maxv - (maxv % n);
				uint64_t v;
				do { v = support::rdrand64(); } while (v >= limit);
				return v % n;
			};

		std::vector<std::string> groups;
		groups.reserve(4);
		if (xmcore->cfg.use_upper) groups.push_back(exclude_ambiguous_fn(UPPER));
		if (xmcore->cfg.use_lower) groups.push_back(exclude_ambiguous_fn(LOWER));
		if (xmcore->cfg.use_digits) groups.push_back(exclude_ambiguous_fn(DIGITS));
		if (xmcore->cfg.use_symbols) groups.push_back(exclude_ambiguous_fn(std::string_view(SYMBOLS)));

		if (groups.empty()) return {};

		const size_t group_count = groups.size();

		std::vector<size_t> counts(group_count, 1u);
		size_t remaining = (length > group_count) ? (length - group_count) : 0u;

		int symbol_idx = -1;
		if (xmcore->cfg.use_symbols)
		{
			for (size_t i = 0; i < group_count; ++i)
			{
				const auto& g = groups[i];
				if (!g.empty())
				{
					for (char ch : g)
					{
						if (SYMBOLS.find(ch) != std::string::npos)
						{
							symbol_idx = static_cast<int>(i);
							break;
						}
					}
					if (symbol_idx >= 0) break;
				}
			}
		}

		if (symbol_idx >= 0 && remaining > 0)
		{
			size_t target = static_cast<size_t>(std::round(xmcore->cfg.symbol_ratio_target * static_cast<double>(length)));
			if (target == 0 && length >= group_count) target = 1;
			size_t assign = std::min(target, remaining);
			counts[static_cast<size_t>(symbol_idx)] += assign;
			remaining -= assign;
		}

		size_t unique_total_chars = 0;
		for (const auto& g : groups) unique_total_chars += g.size();

		if (remaining > 0)
		{
			size_t total_weight = 0;
			for (const auto& g : groups) total_weight += g.size();
			if (total_weight == 0) total_weight = group_count;

			size_t assigned = 0;
			for (size_t i = 0; i < group_count && remaining > 0; ++i)
			{
				double frac = static_cast<double>(groups[i].size()) / static_cast<double>(total_weight);
				size_t give = static_cast<size_t>(std::floor(frac * remaining));
				if (give == 0) give = 1;
				give = std::min(give, remaining);
				counts[i] += give;
				remaining -= give;
				assigned += give;
			}

			for (size_t i = 0; remaining > 0; ++i, --remaining)
				counts[i % group_count]++;

			(void)assigned;
		}

		size_t global_len = 0;
		for (const auto& g : groups) global_len += g.size();
		std::string global_pool;
		global_pool.reserve(global_len);
		for (const auto& g : groups) global_pool.append(g);

		if (global_pool.empty()) return {};

		std::array<char, 256> used{};
		used.fill(0);

		std::string result;
		result.reserve(length);

		for (size_t gi = 0; gi < group_count && result.size() < length; ++gi)
		{
			const auto& pool = groups[gi];
			if (pool.empty()) continue;

			const size_t pool_sz = pool.size();
			for (size_t pick = 0; pick < counts[gi] && result.size() < length; ++pick)
			{
				char chosen = 0;
				bool valid = false;

				for (int attempt = 0; attempt < 32 && !valid; ++attempt)
				{
					uint64_t idx = rand_uniform(pool_sz);
					char c = pool[static_cast<size_t>(idx)];
					unsigned char uc = static_cast<unsigned char>(c);
					if (used[uc]) continue;
					if (!result.empty() && result.back() == c) continue;
					chosen = c;
					valid = true;
				}

				if (!valid)
				{
					uint64_t idx = rand_uniform(pool_sz);
					chosen = pool[static_cast<size_t>(idx)];
					if (!result.empty())
					{
						for (int k = 0; k < 8 && chosen == result.back(); ++k)
							chosen = pool[static_cast<size_t>(rand_uniform(pool_sz))];
					}
				}

				result.push_back(chosen);
				used[static_cast<unsigned char>(chosen)] = 1;
			}
		}

		while (result.size() < length)
		{
			const size_t gp_sz = global_pool.size();
			if (gp_sz == 0) break;
			char c = global_pool[static_cast<size_t>(rand_uniform(gp_sz))];
			unsigned char uc = static_cast<unsigned char>(c);

			if (!result.empty() && result.back() == c)
			{
				bool found = false;
				for (int attempt = 0; attempt < 8 && !found; ++attempt)
				{
					c = global_pool[static_cast<size_t>(rand_uniform(gp_sz))];
					uc = static_cast<unsigned char>(c);
					if (!(!result.empty() && result.back() == c)) found = true;
				}
			}

			if (used[uc])
			{
				size_t current_unique = 0;
				for (size_t i = 0; i < 256; ++i) if (used[i]) ++current_unique;
				if (current_unique < global_pool.size()) continue;
			}

			result.push_back(c);
			used[uc] = 1;
		}

		auto shuffle_secure = [&](std::string& s) noexcept
			{
				size_t n = s.size();
				if (n <= 1) return;
				for (size_t i = n - 1; i > 0; --i)
				{
					size_t j = static_cast<size_t>(rand_uniform(static_cast<uint64_t>(i + 1)));
					if (i != j) std::swap(s[i], s[j]);
				}
			};

		for (int attempt = 0; attempt < 8; ++attempt)
		{
			shuffle_secure(result);
			bool has_adj = false;
			for (size_t i = 1; i < result.size(); ++i)
			{
				if (result[i] == result[i - 1]) { has_adj = true; break; }
			}
			if (!has_adj) break;
		}

		auto is_letter = [](char c) noexcept { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); };

		std::string letters;
		if (xmcore->cfg.use_upper) letters.append(exclude_ambiguous_fn(UPPER));
		if (xmcore->cfg.use_lower) letters.append(exclude_ambiguous_fn(LOWER));

		if (!letters.empty() && !result.empty())
		{
			if (!is_letter(result.front()))
			{
				result.front() = letters[static_cast<size_t>(rand_uniform(letters.size()))];
			}
			if (!is_letter(result.back()))
			{
				result.back() = letters[static_cast<size_t>(rand_uniform(letters.size()))];
			}
		}

		return result;
	}

	static std::vector<uint8_t> process_multiline_data(const std::vector<uint8_t>& data, int mod, bool is_encrypt, const std::array<uint8_t, 32>& key = {}) noexcept
	{
		if (data.empty())
			return {};

		std::vector<uint8_t> result;
		result.reserve(data.size() + 128);

		const uint8_t* begin = data.data();
		const uint8_t* end = begin + data.size();
		const uint8_t* cur = begin;

		std::vector<uint8_t> line_bytes;
		std::vector<uint8_t> processed;
		std::vector<uint8_t> tmp;

		while (cur < end)
		{
			const uint8_t* nl = static_cast<const uint8_t*>(memchr(cur, '\n', static_cast<size_t>(end - cur)));
			const uint8_t* line_end = (nl != nullptr) ? nl : end;
			const uint8_t* logical_end = (line_end > cur && *(line_end - 1) == '\r') ? (line_end - 1) : line_end;

			const size_t line_len = static_cast<size_t>(logical_end - cur);
			if (line_len == 0)
			{
				cur = (nl != nullptr) ? (nl + 1) : end;
				continue;
			}

			line_bytes.assign(cur, cur + line_len);
			processed.clear();

			if (mod == 0)
			{
				if (is_encrypt)
				{
					if (cryptor::encrypt_bin(line_bytes, key, processed))
					{
						tmp.clear();
						if (cryptor::b64_enc(processed, tmp))
							processed.swap(tmp);
						else
							processed.clear();
					}
					else
						processed.clear();
				}
				else
				{
					tmp.clear();
					if (cryptor::b64_dec(line_bytes, tmp))
					{
						if (!cryptor::decrypt_bin(tmp, key, processed))
							processed.clear();
					}
					else
						processed.clear();
				}
			}
			else if (mod == 1)
			{
				if (is_encrypt)
				{
					if (!cryptor::b64_enc(line_bytes, processed))
						processed.clear();
				}
				else
				{
					if (!cryptor::b64_dec(line_bytes, processed))
						processed.clear();
				}
			}
			else if (mod == 2)
			{
				if (is_encrypt)
				{
					auto hash = cryptor::sha512_bytes(line_bytes);
					std::string hex = cryptor::to_hex(hash);
					processed.assign(hex.begin(), hex.end());
				}
				else
					processed.assign(line_bytes.begin(), line_bytes.end());
			}

			if (!is_encrypt && !processed.empty())
			{
				const bool has_newline =
					std::find(processed.begin(), processed.end(), static_cast<uint8_t>('\n')) != processed.end();

				if (has_newline)
				{
					result.insert(result.end(), {'/', '*'});
					result.insert(result.end(), processed.begin(), processed.end());
					result.insert(result.end(), {'*', '/', '\n'});
				}
				else
				{
					result.insert(result.end(), processed.begin(), processed.end());
					result.push_back('\n');
				}
			}
			else
			{
				result.insert(result.end(), processed.begin(), processed.end());
				result.push_back('\n');
			}

			if (!processed.empty())
			{
				SecureZeroMemory(processed.data(), processed.size());
				processed.clear();
			}
			if (!line_bytes.empty())
			{
				SecureZeroMemory(line_bytes.data(), line_bytes.size());
				line_bytes.clear();
			}

			cur = (nl != nullptr) ? (nl + 1) : end;
		}

		if (!result.empty() && result.back() == '\n')
			result.pop_back();

		return result;
	}

	inline void string_enc_dec(bool is_encrypt) noexcept
	{
		const int mode = xmcore->cfg.crypt_mode;
		const bool single_line = xmcore->cfg.single_line;

		if (xmcore->cfg.input_data.empty())
			return;

		std::array<uint8_t, 32> aes_key{};

		if (mode == 0)
		{
			if (xmcore->cfg.key.empty())
				return;

			std::array<uint8_t, 64> sha512_key = cryptor::sha512_bytes(xmcore->cfg.key);
			std::copy_n(sha512_key.begin(), 32, aes_key.begin());
			SecureZeroMemory(sha512_key.data(), sha512_key.size());
		}

		auto& tmp_str = xmcore->cfg.input_data;
		std::vector<uint8_t> in(reinterpret_cast<const uint8_t*>(tmp_str.data()), reinterpret_cast<const uint8_t*>(tmp_str.data()) + tmp_str.size());
		std::vector<uint8_t> out;
		std::vector<uint8_t> tmp;

		if (mode == 0)
		{
			if (single_line)
			{
				if (is_encrypt)
				{
					if (cryptor::encrypt_bin(in, aes_key, out))
					{
						tmp.clear();
						if (cryptor::b64_enc(out, tmp))
							out.swap(tmp);
						else
							out.clear();
					}
				}
				else
				{
					tmp.clear();
					if (cryptor::b64_dec(in, tmp))
					{
						if (!cryptor::decrypt_bin(tmp, aes_key, out))
							out.clear();
					}
					else
						out.clear();
				}
			}
			else
				out = process_multiline_data(in, 0, is_encrypt, aes_key);
		}
		else if (mode == 1)
		{
			if (single_line)
			{
				if (is_encrypt)
				{
					if (!cryptor::b64_enc(in, out))
						out.clear();
				}
				else
				{
					if (!cryptor::b64_dec(in, out))
						out.clear();
				}
			}
			else
				out = process_multiline_data(in, 1, is_encrypt, aes_key);
		}
		else if (mode == 2)
		{
			if (single_line)
			{
				if (is_encrypt)
				{
					auto hash = cryptor::sha512_bytes(in);
					std::string hex = cryptor::to_hex(hash);
					out.assign(hex.begin(), hex.end());
				}
				else
					out = in;
			}
			else
				out = process_multiline_data(in, 2, is_encrypt, aes_key);
		}

		xmcore->cfg.output_data.assign(reinterpret_cast<const char*>(out.data()),
			reinterpret_cast<const char*>(out.data()) + out.size());

		SecureZeroMemory(aes_key.data(), aes_key.size());
	}

	inline void file_enc_dec(bool is_encrypt) noexcept
	{
		if (xmcore->cfg.key.empty() || xmcore->cfg.file_path.empty())
			return;

		const fs::path src_path = xmcore->cfg.file_path;
		if (!fs::exists(src_path) || !fs::is_regular_file(src_path))
			return;

		std::array<uint8_t, 64> sha512_key = cryptor::sha512_bytes(xmcore->cfg.key);
		std::array<uint8_t, 32> aes_key;
		std::copy_n(sha512_key.begin(), 32, aes_key.begin());
		SecureZeroMemory(sha512_key.data(), sha512_key.size());

		const std::wstring suffix = is_encrypt ? L"_enc" : L"_dec";
		const std::wstring rdname = support::random_str<wchar_t>(5);
		const fs::path dst_path = src_path.parent_path() / (rdname + suffix + src_path.extension().wstring());

		bool ok = false;
		if (is_encrypt) ok = cryptor::encrypt_file(src_path, dst_path, aes_key);
		else ok = cryptor::decrypt_file(src_path, dst_path, aes_key);

		SecureZeroMemory(aes_key.data(), aes_key.size());
		if (!ok) remove(dst_path);
	}

	namespace splmrg
	{
		constexpr size_t BUF_SIZE = 8ull << 20;
		inline constexpr std::array<uint8_t, 7> SIGNATURE_BYTES = {'T', 'R', '4', 'T', '4', 'T', '4'};
		inline constexpr size_t sigs = SIGNATURE_BYTES.size();
	}

	__forceinline std::array<uint8_t, 64> sha512_file(const std::filesystem::path& path) noexcept
	{
		std::array<uint8_t, 64> digest{};

		if (!std::filesystem::exists(path) || !std::filesystem::is_regular_file(path))
			return digest;

		HANDLE fh = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
			OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);

		if (fh == INVALID_HANDLE_VALUE)
			return digest;

		uint8_t* buffer = static_cast<uint8_t*>(_aligned_malloc(splmrg::BUF_SIZE, 64));
		if (!buffer)
		{
			CloseHandle(fh);
			return digest;
		}

		sha512_t ctx;
		DWORD br = 0;
		while (ReadFile(fh, buffer, static_cast<DWORD>(splmrg::BUF_SIZE), &br, nullptr) && br > 0)
			ctx.update(buffer, br);

		ctx.finish(digest.data());
		_aligned_free(buffer);
		CloseHandle(fh);
		return digest;
	}

	inline void split_file() noexcept
	{
		if (xmcore->cfg.file_path.empty() || xmcore->cfg.split_num <= 0)
			return;

		const std::filesystem::path src_path = xmcore->cfg.file_path;
		if (!std::filesystem::exists(src_path) || !std::filesystem::is_regular_file(src_path))
			return;

		const uint64_t total_size = std::filesystem::file_size(src_path);
		if (total_size == 0) return;

		const int requested_parts = std::max(1, xmcore->cfg.split_num);
		const size_t split_count = static_cast<size_t>(std::min<uint64_t>(requested_parts, std::max<uint64_t>(1ULL, total_size)));
		const uint64_t part_size = total_size / split_count;
		const uint64_t remainder = total_size % split_count;
		const std::filesystem::path out_dir = src_path.parent_path() / support::random_str<wchar_t>(8);

		std::error_code ec;
		if (std::filesystem::exists(out_dir, ec))
		{
			if (!std::filesystem::is_directory(out_dir, ec) || ec) return;
		}
		else
		{
			if (!std::filesystem::create_directories(out_dir, ec) || ec) return;
		}

		HANDLE file_in = CreateFileW(src_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
		if (file_in == INVALID_HANDLE_VALUE)
			return;

		std::vector<uint8_t> buffer(splmrg::BUF_SIZE);

		uint64_t bytes_left = total_size;

		std::wstring base_name = src_path.stem().wstring();
		std::wstring ext = src_path.extension().wstring();

		bool total_fail = false;
		DWORD bytes_read = 0, bytes_written = 0;

		for (size_t i = 0; i < split_count && bytes_left > 0; ++i)
		{
			uint64_t part_data = (i == split_count - 1) ? (part_size + remainder) : part_size;

			std::wostringstream ss;

			ss << base_name << L"_part" << std::setw(3) << std::setfill(L'0') << (static_cast<int>(i) + 1) << L"_" << support::random_str<wchar_t>(5) << ext;
			std::filesystem::path part_path = out_dir / ss.str();

			HANDLE file_out = CreateFileW(part_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (file_out == INVALID_HANDLE_VALUE)
			{
				total_fail = true;
				break;
			}

			uint32_t part_index = static_cast<uint32_t>(i + 1);
			if (!WriteFile(file_out, splmrg::SIGNATURE_BYTES.data(), static_cast<DWORD>(splmrg::sigs), &bytes_written, nullptr) ||
				!WriteFile(file_out, &part_index, sizeof(part_index), &bytes_written, nullptr))
			{
				CloseHandle(file_out);
				std::filesystem::remove(part_path, ec);
				total_fail = true;
				break;
			}

			uint64_t remaining = part_data;
			bool abort_part = false;
			while (remaining > 0)
			{
				const DWORD chunk = static_cast<DWORD>(std::min<uint64_t>(splmrg::BUF_SIZE, remaining));
				if (!ReadFile(file_in, buffer.data(), chunk, &bytes_read, nullptr) || bytes_read == 0)
				{
					abort_part = true;
					break;
				}
				if (!WriteFile(file_out, buffer.data(), bytes_read, &bytes_written, nullptr))
				{
					abort_part = true;
					break;
				}
				remaining -= bytes_read;
				bytes_left -= bytes_read;
			}

			CloseHandle(file_out);
			if (abort_part)
			{
				std::filesystem::remove(part_path, ec);
				total_fail = true;
				break;
			}
		}

		CloseHandle(file_in);
		if (total_fail)
			std::filesystem::remove_all(out_dir, ec);
	}

	inline void merge_parts() noexcept
	{
		if (xmcore->cfg.dir_path.empty()) return;
		const std::filesystem::path dir = xmcore->cfg.dir_path;
		if (!std::filesystem::exists(dir) || !std::filesystem::is_directory(dir)) return;

		std::vector<std::filesystem::path> candidates;

		for (const auto& e : std::filesystem::directory_iterator(dir))
			if (e.is_regular_file()) candidates.push_back(e.path());

		if (candidates.empty()) return;

		struct part_info { std::filesystem::path path; uint32_t idx; };
		std::vector<part_info> verified_parts;

		for (const auto& part_path : candidates)
		{
			HANDLE file_in = CreateFileW(part_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
			if (file_in == INVALID_HANDLE_VALUE) continue;

			std::array<uint8_t, splmrg::sigs> sig_buf{};
			DWORD bytes_read = 0;
			uint32_t idx = 0;

			if (!ReadFile(file_in, sig_buf.data(), static_cast<DWORD>(sig_buf.size()), &bytes_read, nullptr) || bytes_read != sig_buf.size())
			{
				CloseHandle(file_in);
				continue;
			}
			if (std::memcmp(sig_buf.data(), splmrg::SIGNATURE_BYTES.data(), splmrg::sigs) != 0)
			{
				CloseHandle(file_in);
				continue;
			}
			if (!ReadFile(file_in, &idx, sizeof(idx), &bytes_read, nullptr) || bytes_read != sizeof(idx))
			{
				CloseHandle(file_in);
				continue;
			}
			CloseHandle(file_in);
			verified_parts.push_back({part_path, idx});
		}

		if (verified_parts.empty()) return;

		std::sort(verified_parts.begin(), verified_parts.end(), [](const part_info& a, const part_info& b) { return a.idx < b.idx; });

		std::vector<part_info> unique_parts;

		uint32_t last_index = 0;
		for (const auto& p : verified_parts)
		{
			if (p.idx == last_index) continue;
			unique_parts.push_back(p);
			last_index = p.idx;
		}
		if (unique_parts.empty()) return;

		const std::filesystem::path merged_path = dir / support::random_str<wchar_t>(12);
		HANDLE file_out = CreateFileW(merged_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file_out == INVALID_HANDLE_VALUE) return;

		std::vector<uint8_t> buffer(splmrg::BUF_SIZE);
		for (const auto& part : unique_parts)
		{
			HANDLE file_in = CreateFileW(part.path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
			if (file_in == INVALID_HANDLE_VALUE) continue;

			LARGE_INTEGER li; li.QuadPart = splmrg::sigs + sizeof(uint32_t);
			SetFilePointerEx(file_in, li, nullptr, FILE_BEGIN);

			DWORD bytes_read = 0, bytes_written = 0;
			while (ReadFile(file_in, buffer.data(), static_cast<DWORD>(splmrg::BUF_SIZE), &bytes_read, nullptr) && bytes_read > 0)
			{
				if (!WriteFile(file_out, buffer.data(), bytes_read, &bytes_written, nullptr))
				{
					CloseHandle(file_in);
					CloseHandle(file_out);
					std::filesystem::remove(merged_path);
					return;
				}
			}
			CloseHandle(file_in);
		}
		CloseHandle(file_out);
	}
}