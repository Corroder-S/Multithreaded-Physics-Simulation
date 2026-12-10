#include <cstdlib>

#include "../Common/LaunchMenu.h"
#include "PhysicsAppSettings.h"
#include "PhysicsBench.h"
#include "PhysicsTest.h"
#include "PhysicsWindow.h"

/*
* ============================================================
* SUJET 3 - PHYSIQUE : PROGRAMME PRINCIPAL
* ============================================================
*
* Lancé avec F5, le programme affiche un menu dans la console :
*   1. la fenêtre, avec le HUD et le défi
*   2. le test : le monde multi doit donner exactement le même résultat que le mono
*   3. le bench : 1, 2, 4 et 8 threads sans fenêtre, résultats dans bench_physique.csv
*   4. une capture d'écran automatique (capture_physique.png), puis le programme se ferme
* Les mêmes modes existent en argument (--test, --bench, --capture) pour lancer sans menu.
*
* Toujours mesurer en Release.
*/

int main(int _argc, char* _argv[])
{
	const PhysicsAppSettings _settings;
	const LaunchMode _mode = LaunchMenu::Choose(_argc, _argv, _settings.title);

	int _result = EXIT_SUCCESS;
	switch (_mode)
	{
	case LaunchMode::Window:
		_result = PhysicsWindow(_settings).Run(0);
		break;
	case LaunchMode::Test:
		_result = PhysicsTest(_settings).Run();
		break;
	case LaunchMode::Bench:
		_result = PhysicsBench(_settings).Run();
		break;
	case LaunchMode::Capture:
	case LaunchMode::CaptureMulti:
		_result = PhysicsWindow(_settings).Run(_settings.captureFrame);
		break;
	case LaunchMode::Quit:
		break;
	}

	if (LaunchMenu::IsInteractive(_argc) && (_mode == LaunchMode::Test || _mode == LaunchMode::Bench))
	{
		LaunchMenu::WaitForEnter();
	}
	return _result;
}
