#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include "json.hpp"

using json = nlohmann::json;

int main()
{
	std::string target_path;
	bool found = false;
	
	for (const auto& entry : std::filesystem::directory_iterator("."))
	{
		if (entry.is_regular_file())
		{
			std::string filename = entry.path().string();
			if (filename.size() >= 5 && filename.substr(filename.size() - 5) == ".json")
			{
				target_path = filename;
				found = true;
				break;
			}
		}
	}
	
	if (!found)
	{
		std::cerr << "No json file found in current directory." << std::endl;
		while (true) std::cin>>target_path;
		return 1;
	}
	
	std::ifstream file(target_path);
	if (!file.is_open())
	{
		std::cerr << "Failed to open " << target_path << std::endl;
		while (true) std::cin>>target_path;
		return 1;
	}
	
	try
	{
		json data;
		file >> data;
		std::cout << "Parsed content:" << std::endl;
		std::cout << data.dump(4) << std::endl;
	}
	catch (const json::parse_error& e)
	{
		std::cerr << "Parse error: " << e.what() << std::endl;
		while (true) std::cin>>target_path;
		return 1;
	}
	while (true) std::cin>>target_path;
	return 0;
}

