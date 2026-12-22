#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <set>
#include <cstdlib>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;

// 获取当前可执行文件完整路径
fs::path get_executable_path()
{
#ifdef _WIN32
	char buf[MAX_PATH] = {};
	DWORD len = GetModuleFileNameA(nullptr, buf, MAX_PATH);
	if (len == 0)
	{
		throw std::runtime_error("GetModuleFileNameA failed");
	}
	return fs::path(buf);
#else
	// Linux /proc/self/exe
	return fs::read_symlink("/proc/self/exe");
#endif
}

// 生成不冲突的输出文件名：在base_dir下生成
fs::path get_unique_output_path(const fs::path& base_dir)
{
	const std::string base_name = "tree_of_this_directory.txt";
	fs::path candidate = base_dir / base_name;
	
	if (!fs::exists(candidate))
	{
		return candidate;
	}
	
	int n = 1;
	while (true)
	{
		fs::path p = base_dir / ("tree_of_this_directory_" + std::to_string(n) + ".txt");
		if (!fs::exists(p))
		{
			return p;
		}
		++n;
	}
}

// 递归打印目录树写入流
void write_tree(std::ofstream& out,
				const fs::path& current,
				int depth,
				const std::set<std::string>& exclude_names)
{
	std::vector<fs::path> entries;
	for (const auto& entry : fs::directory_iterator(current))
	{
		entries.push_back(entry.path());
	}
	
	// 排序：目录优先，然后字典序
	std::sort(entries.begin(), entries.end(), [](const fs::path& a, const fs::path& b)
			  {
		bool aIsDir = fs::is_directory(a);
		bool bIsDir = fs::is_directory(b);
		if (aIsDir != bIsDir)
			return aIsDir > bIsDir;
		return a.filename().string() < b.filename().string();
	});
	
	for (const auto& p : entries)
	{
		std::string fname = p.filename().string();
		if (exclude_names.count(fname) > 0)
			continue;
		
		bool isDir = fs::is_directory(p);
		std::string indent(depth, ' ');
		if (isDir)
		{
			out << indent << fname << "/\n";
			write_tree(out, p, depth + 1, exclude_names);
		}
		else
		{
			out << indent << fname << '\n';
		}
	}
}

// ========== 新增：循环获取合法目标目录 ==========
fs::path input_target_path(const fs::path& exe_parent)
{
	std::string line;
	while (true)
	{
		std::cout << "Target Path, Empty to Default: \n";
		std::getline(std::cin, line);
		
		// 空输入：返回exe所在目录
		if (line.empty())
		{
			std::cout << "Default Directory: " << exe_parent << "\n";
			return exe_parent;
		}
		
		fs::path input_path(line);
		// 规范化路径（处理 . .. / \ 等）
		std::error_code ec;
		auto abs_path = fs::absolute(input_path, ec);
		if (ec)
		{
			std::cerr << "Parse Error: " << ec.message() << "\nType Again: \n";
			continue;
		}
		
		if (!fs::exists(abs_path, ec))
		{
			std::cerr << "Error: Directory Didnot Exist! \nType Again: \n";
			continue;
		}
		if (!fs::is_directory(abs_path, ec))
		{
			std::cerr << "Error: Not A Directory! \nType Again: \n";
			continue;
		}
		if (ec)
		{
			std::cerr << "Cannot Open Directory: " << ec.message() << "\nType Again: \n";
			continue;
		}
		
		std::cout << "Target Path: " << abs_path << "\n";
		return abs_path;
	}
}

int main()
{
	try
	{
		fs::path exePath = get_executable_path();
		fs::path exeParent = exePath.parent_path();
		
		// 让用户输入rootDir
		fs::path rootDir = input_target_path(exeParent);
		
		std::set<std::string> exclude;
		// 可执行文件本身，只有exe在rootDir里面才需要排除，否则不用
		if (exePath.parent_path() == rootDir)
		{
			exclude.insert(exePath.filename().string());
		}
		
		// 输出文件放在【目标rootDir】下（跟着目标目录走，而不是固定exe目录）
		fs::path outPath = get_unique_output_path(rootDir);
		exclude.insert(outPath.filename().string());
		
		std::ofstream out(outPath);
		if (!out.is_open())
		{
			std::cerr << "Cannot Open File: " << outPath << std::endl;
			return EXIT_FAILURE;
		}
		
		out << rootDir.filename().string() << "/\n";
		write_tree(out, rootDir, 0, exclude);
		
		out.close();
		std::cout << "\nOK: " << outPath << std::endl;
	}
	catch (const fs::filesystem_error& e)
	{
		std::cerr << "Filesystem Error: " << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	catch (const std::exception& e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}

