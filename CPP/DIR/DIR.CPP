#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <set>
#include <cstdlib>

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
	// Linux 可替换为 /proc/self/exe
	return fs::read_symlink("/proc/self/exe");
#endif
}

// 生成不冲突的输出文件名：tree_of_this_directory.txt，存在则 tree_of_this_directory_1.txt, _2 ...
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
		// 拆分名称与扩展名
		fs::path p = base_dir / ("tree_of_this_directory_" + std::to_string(n) + ".txt");
		if (!fs::exists(p))
		{
			return p;
		}
		++n;
	}
}

// 递归打印目录树，写入流
void write_tree(std::ofstream& out,
				const fs::path& current,
				int depth,
				const std::set<std::string>& exclude_names)
{
	// 排序，目录优先，名称字典序，保证输出稳定
	std::vector<fs::path> entries;
	for (const auto& entry : fs::directory_iterator(current))
	{
		entries.push_back(entry.path());
	}
	std::sort(entries.begin(), entries.end(), [](const fs::path& a, const fs::path& b)
			  {
		bool aIsDir = fs::is_directory(a);
		bool bIsDir = fs::is_directory(b);
		if (aIsDir != bIsDir)
			return aIsDir > bIsDir; // 目录排在前面
		return a.filename().string() < b.filename().string();
	});
	
	for (const auto& p : entries)
	{
		std::string fname = p.filename().string();
		if (exclude_names.count(fname) > 0)
			continue;
		
		bool isDir = fs::is_directory(p);
		
		// 缩进：depth层，每一层一个 ' '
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

int main()
{
	try
	{
		fs::path exePath = get_executable_path();
		fs::path rootDir = exePath.parent_path(); // 程序所在目录
		
		// 需要排除的文件名集合
		std::set<std::string> exclude;
		exclude.insert(exePath.filename().string()); // 程序本身
		// 注意：输出文件名是动态生成，所以在生成完输出文件名之后，把它的文件名加入排除集合
		fs::path outPath = get_unique_output_path(rootDir);
		exclude.insert(outPath.filename().string());
		
		std::ofstream out(outPath);
		if (!out.is_open())
		{
			std::cerr << "Cannot open output file: " << outPath << std::endl;
			return EXIT_FAILURE;
		}
		
		// 根目录第一行，对应样例第一行 /Code
		out << rootDir.filename().string() << "/\n";
		write_tree(out, rootDir, 0, exclude);
		
		out.close();
		std::cout << "Done! Tree saved to: " << outPath << std::endl;
	}
	catch (const fs::filesystem_error& e)
	{
		std::cerr << "Filesystem error: " << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	catch (const std::exception& e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}

