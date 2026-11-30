#pragma once

#define DEFAULT_MAX_NUMBER_OF_PEDS 25.0f
#define DEFAULT_MAX_NUMBER_OF_CARS 12.0f

class CIniFile
{
public:
	static void LoadIniFile();

	static Real PedNumberMultiplier;
	static Real CarNumberMultiplier;
};
