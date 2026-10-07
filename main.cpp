
#define BILAF 0
#define CERNAF 1

#include <stdio.h>
#include <math.h>
#include <pthread.h>
#include <cstring>
#include <cstdlib>

static const unsigned AI_PRACOVNICI = 0;
static const int AI_CAS_MS = 8000;
static const int AI_MAX_HLOUBKA = 32;
#include <thread>
#include <mutex>
#include <atomic>
#include <memory>
#include <time.h>
#include <SDL/SDL.h>
#include "sachovnice.h"
#include "grafika.h"
#include "menu.h"
#include "uci.h"
#include <pthread.h>


int main(int argc, char** argv)
{	
	unsigned aiPracovnici = AI_PRACOVNICI;
	bool uci = false;
	for (int i = 1; i < argc; ++i) {
		if (!strcmp(argv[i], "--uci")) { uci = true; continue; }
		if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
			printf("Pouziti: %s [--threads auto|0..256] [--uci]\n"
				"  --uci: headless sachovy engine pro externi GUI\n"
				"  0 nebo auto: automaticky pocet pracovniku\n"
				"  1..256: nejvyse tolik vyhledavacich pracovniku\n"
				"  Vychozi limit z main.cpp: %u (0 = auto)\n", argv[0], AI_PRACOVNICI);
			return 0;
		}
		const char* hodnota = NULL;
		if (!strcmp(argv[i], "--threads") && i + 1 < argc) hodnota = argv[++i];
		else if (!strncmp(argv[i], "--threads=", 10)) hodnota = argv[i] + 10;
		if (!hodnota) {
			fprintf(stderr, "Neznamy nebo neuplny parametr: %s (viz --help)\n", argv[i]);
			return 2;
		}
		if (!strcmp(hodnota, "auto")) { aiPracovnici = 0; continue; }
		unsigned pocet = 0;
		bool platny = *hodnota != '\0';
		for (const char* c = hodnota; *c && platny; ++c) {
			if (*c < '0' || *c > '9') { platny = false; break; }
			pocet = pocet * 10 + unsigned(*c - '0');
			if (pocet > 256) platny = false;
		}
		if (!platny) {
			fprintf(stderr, "--threads vyzaduje auto nebo cele cislo 0..256\n");
			return 2;
		}
		aiPracovnici = pocet;
	}
	if (uci) return spustUci(aiPracovnici);
	printf("AI: limit pracovniku %u (0 = auto), cas %d ms, hloubka %d\n",
		aiPracovnici, AI_CAS_MS, AI_MAX_HLOUBKA);
	bool fullscreen = false;
	Obrazovka* obrazovka = Obrazovka::instance();
	obrazovka->inicializuj(1920, 1080, 0, fullscreen ? SDL_FULLSCREEN : 0);
	Menu m;
	Menu f;
	Menu cerneBody;
	Menu bileBody;
	Menu tahujuzpet;



    Menu Body;
    char hodnota[20] = {};
    char stavHry[64] = {};
    Menu Stav;

	Sachovnice s;
	std::thread aiVlakno;
	std::mutex aiVysledekMutex;
	Tah aiVysledek = {};
	StatistikyHledani aiStatistiky;
	std::atomic<bool> aiPremysli(false);
	std::atomic<bool> aiHotovo(false);
	tahujuzpet.pridej(new Tlacitko("tah zpet",[&](){
	}));

	f.pridej(new Tlacitko("fullscreen",[&](){

	}));

	m.pridej(new Tlacitko("reset figurek", [&]() {
	}));

	Body.pridej(new Tlacitko(hodnota,[&](){
	}));
	Stav.pridej(new Tlacitko(stavHry, [](){}));
	srand(time(NULL));
	while(1)
	{

        if (s.barvicka == CERNAF && !aiPremysli && !aiHotovo && !s.jeKonecHry()) {
			aiPremysli = true;
			std::shared_ptr<Sachovnice> hledani(new Sachovnice(s, true));
			aiVlakno = std::thread([&, hledani, aiPracovnici]() {
				Tah tah = hledani->najdiTahRobota(AI_CAS_MS, AI_MAX_HLOUBKA, aiPracovnici);
				std::lock_guard<std::mutex> zamyk(aiVysledekMutex);
				aiVysledek = tah;
				aiStatistiky = hledani->statistiky;
				aiHotovo = true;
			});
		}
		if (aiHotovo) {
			if (aiVlakno.joinable()) aiVlakno.join();
			Tah tah;
			StatistikyHledani statistiky;
			{
				std::lock_guard<std::mutex> zamyk(aiVysledekMutex);
				tah = aiVysledek;
				statistiky = aiStatistiky;
			}
			printf("Hledani: hloubka %d, pozice %llu, cas %.1f ms, pozice/s %.0f, tabulka %llu, pracovnici %u%s\n",
				statistiky.dokoncenaHloubka, (unsigned long long)statistiky.pocetPozic, statistiky.casMs,
				statistiky.casMs > 0 ? statistiky.pocetPozic * 1000.0 / statistiky.casMs : 0,
				(unsigned long long)statistiky.zasahyTabulky, statistiky.pocetPracovniku,
				statistiky.zKnihy ? ", kniha" : "");
			if (tah.fromX >= 0 && tah.fromX < 8)
				s.pohni(tah.fromY, tah.fromX, tah.toY, tah.toX, tah.promoceTyp);
			aiHotovo = false;
			aiPremysli = false;
        }
        sprintf(hodnota,"%d",s.hodnota);
	sprintf(hodnota,"%d",s.hodnota);






		obrazovka->smaz();
		
		/* zacatek kresleni */
		s.kresli();

		//s.prank();

		m.kresli(1200,150,1670,250);
		f.kresli(1200,300,1670,400);
		tahujuzpet.kresli(1200,450,1670,550);
		Body.kresli(1200,600,1670,750);
        snprintf(stavHry, sizeof(stavHry), "%s", s.textKonceHry());
        if (stavHry[0]) Stav.kresli(1200,800,1870,900);
		/* konec kresleni */
		obrazovka->aktualizuj();
		
		SDL_Event event;
		while(SDL_PollEvent(&event))
		{
			switch(event.type)
			{
			case SDL_QUIT:
				if (aiVlakno.joinable()) aiVlakno.join();
				SDL_Quit();
				return 0;
			case SDL_MOUSEBUTTONDOWN:


				if (aiPremysli) break;
                if(1199<event.button.x && event.button.x < 1671 && 450 < event.button.y && event.button.y < 550)
				{
                    s.tahniZpetuser();
				}
				if(1199<event.button.x && event.button.x < 1671 && 150 < event.button.y && event.button.y < 250)
				{
					s.reset();
				}
				if(1199<event.button.x && event.button.x < 1671 && 300 < event.button.y && event.button.y < 400)
				{
					fullscreen = !fullscreen;
					obrazovka->inicializuj(1920, 1080, 0, fullscreen ? SDL_FULLSCREEN : 0);
				}
				s.klik(event.button.x,event.button.y);
				break;

			case SDL_KEYDOWN:
				switch(event.key.keysym.sym)
				{
				case SDLK_r:
					s.nastavPromoci(1); // rook
					break;
				case SDLK_n:
					s.nastavPromoci(2); // knight
					break;
				case SDLK_b:
					s.nastavPromoci(3); // bishop
					break;
				case SDLK_q:
					s.nastavPromoci(4); // queen (default)
					break;
				case SDLK_ESCAPE:
					if (aiVlakno.joinable()) aiVlakno.join();
					SDL_Quit();
					return 0;
				}
				break;
			}
		}
	}
}
