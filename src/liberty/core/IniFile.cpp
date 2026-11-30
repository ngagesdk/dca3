#include "common.h"

#include "IniFile.h"

#include "CarCtrl.h"
#include "FileMgr.h"
#include "main.h"
#include "Population.h"

Real CIniFile::PedNumberMultiplier = 0.6f;	// dreamcast default
Real CIniFile::CarNumberMultiplier = 0.6f;	// dreamcast default

void CIniFile::LoadIniFile()
{
	CFileMgr::SetDir("");
	// gta3.ini is ignored for now
	#if 0
	int f = CFileMgr::OpenFile("gta3.ini", "r");
	if (f){
		CFileMgr::ReadLine(f, gString, 200);
		ScanReals(gString, "%f", &PedNumberMultiplier);
		PedNumberMultiplier = Min(3.0f, Max(0.5f, PedNumberMultiplier));
		CFileMgr::ReadLine(f, gString, 200);
		ScanReals(gString, "%f", &CarNumberMultiplier);
		CarNumberMultiplier = Min(3.0f, Max(0.5f, CarNumberMultiplier));
		CFileMgr::CloseFile(f);
	}
	#endif
	CPopulation::MaxNumberOfPedsInUse = (int32)(PedNumberMultiplier * DEFAULT_MAX_NUMBER_OF_PEDS);
	CCarCtrl::MaxNumberOfCarsInUse = (int32)(CarNumberMultiplier * DEFAULT_MAX_NUMBER_OF_CARS);
}