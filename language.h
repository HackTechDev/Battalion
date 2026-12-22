/**********************************************************/
/*   File added in the 2004 Release                       */
/*   Here are stored all literal strings so it is easy    */
/*   to do a translation of the game to other languages   */
/*                                                        */
/*                                                        */
/**********************************************************/

#ifndef LANGUAGE_H
#define LANGUAGE_H

#ifdef SPANISHLANG
static    char str_energy[]		= "energia:";
static    char str_paused[]		= "<p>ausado";
static    char str_grabbed[]	= "en<g>anchado";

/**********************************************/
static    char str_score[]	= "puntos";
static    char str_highscores[]	= "Mejores Puntuaciones";
static    char str_none[]	= "ninguno";

/***********************************************/
static    char str_views[]	= "Vistas:";
static    char str_views1[]	= "-Monstruo";
static    char str_views2[]	= "-Aerea";
static    char str_views3[]	= "-Ejercito";

static    char onstring[]		= " (ON)";
static    char offstring[]		= " (OFF)";
static    char linstring[]		= " (VEC)";
static    char lowstring[]		= " (BAJO)";
static    char medstring[]		= " (MEDIO)";
static    char highstring[]		= " (ALTO)";
static    char unavailablestring[] 	= " ( - )";

static    char str_mouse_keys[]		= "raton/flechas";
static    char str_shoot[]		= "boton/x";
static    char str_az[]		    = "a z";

static    char str_grab[]		    = "-PtGrab";
/* static    char videoEnglish[]	= "-3D"; */

static    char str_rotate[]		= "- Rotar Vista";
static    char str_ijkl[]		= "ijkl";
static    char str_showcase[]	= "-Ayuda";

static    char str_pause[]		= "-Pausa";
static    char str_detail[]		= "-Grafic";
static    char str_sound[]		= "-Sonido";
static    char str_music[]		= "-Musica";


static    char str_controls[]		= "-Control:";
static    char str_options[]		= "-Opciones:";
static    char str_move[]		    = "-Mover";
static    char str_attack[]		    = "-Ataque";
static    char str_tilthead[]		= "-Inclinacion";

static    char str_space[]		= "Pulsa espacio para empezar";

static    char str_googelon[]	= "Googelon-6";    
static    char str_techs[]		= "Techs-7";    
static    char str_vapour[]		= "El Vapor-8";    
static    char str_flutter[]		= "Flutter-9";
static    char str_mekagon[]		= "Mekagon-0";

static    char str_andy[]		= "andy johnson's";
static    char str_version[]		= "2004b";

static char str_choosemonster[]     = "Elige tu monstruo:";
static char str_hero[]     = "Heroe";

static char str_tank[]     = "Tanque";
static char str_helo[]     = "Helo";
static char str_maser[]     = "Maser";
static char str_hunter[]     = "Caza";
static char str_launcher[]     = "Lazadera";
static char str_fighter[]     = "Fragata";
static char str_bomber[]     = "Bomber";
static char str_mechag[]     = "MechaG";

static char str_googelondest[] = "Googelon destruyo";
static char str_vapourdest[] = "El Vapor destruyo";
static char str_techsdest[] = "Techs destruyo";
static char str_flutterdest[] = "Flutter destruyo";
static char str_mekagondest[] = "Mekagon destruyo";


static char str_nothing[] = "...nada";
static char str_monstersdestroyed[] = "los monstruos destruyeron"; 

static char str_victory[] = "Victoria!  Puntos:";
static char str_citydestroyed[] = "destruida!";
static char str_bonus[] = "Bonus:";
static char str_buildings[] = "edificios";
static char str_difficulty[] = "Dificultad";
static char * str_difficulties[] = {"facil", "normal", "dificil"};
static char str_combo[] = "combo";
static char str_startcity[] = "Ciudad";
static char str_mode[] = "Modo";
static char str_campaign[] = "historia";
static char str_survival[] = "supervivencia";
static char str_wave[] = "oleada";
static char str_speed[] = "velocidad";
static char str_shield[] = "escudo";
static char str_boss[] = "MechaG gigante!";
static char str_choosekeys[] = "Elige las teclas";
static char str_spacekey[] = "espacio";
static char str_arrows[] = "flechas";
static char str_keyshelp1[] = "Intro: cambiar  Esc: volver";
static char str_keyshelp2[] = "Retroceso: teclas originales";
static char * str_actions[NUMACTIONS] = {"Avanzar", "Retroceder", "Izquierda", "Derecha",
	"Atacar", "Especial", "Mirar arriba", "Mirar abajo", "Vista arriba", "Vista abajo",
	"Vista izq.", "Vista der.", "Mapa +", "Mapa -",
	"Pausa", "Detalle", "Sonido", "Musica", "Minimapa"};

#elif defined(FRENCHLANG)

/* the accented letters are Latin-1 characters written in octal, see font.c */

static    char str_energy[]		= "\351nergie:";
static    char str_paused[]		= "<p>ause";
static    char str_grabbed[]	= "<g> souris";

/**********************************************/
static    char str_score[]	= "points";
static    char str_highscores[]	= "Meilleurs scores";
static    char str_none[]	= "aucun";

/***********************************************/
static    char str_views[]	= "Vues:";
static    char str_views1[]	= "-Monstre";
static    char str_views2[]	= "-A\351rienne";
static    char str_views3[]	= "-Arm\351e";

static    char onstring[]		= " (ON)";
static    char offstring[]		= " (OFF)";
static    char linstring[]		= " (VEC)";
static    char lowstring[]		= " (BAS)";
static    char medstring[]		= " (MOYEN)";
static    char highstring[]		= " (HAUT)";
static    char unavailablestring[] 	= " ( - )";

static    char str_mouse_keys[]		= "fl\350ches";
static    char str_shoot[]		= "x";
static    char str_az[]		    = "a z";

static    char str_grab[]		    = "-PtGrab";
/* static    char videoEnglish[]	= "-3D"; */

static    char str_rotate[]		= "- Tourner la vue";
static    char str_ijkl[]		= "ijkl";
static    char str_showcase[]	= "-Aide";

static    char str_pause[]		= "-Pause";
static    char str_detail[]		= "-D\351tail";
static    char str_sound[]		= "-Son";
static    char str_music[]		= "-Musique";


static    char str_controls[]		= "-Commandes:";
static    char str_options[]		= "-Options:";
static    char str_move[]		    = "-Bouger";
static    char str_attack[]		    = "-Attaquer";
static    char str_tilthead[]		= "-Viser";

static    char str_space[]		= "Appuyez sur espace";

static    char str_googelon[]	= "Googelon-6";    
static    char str_techs[]		= "Techs-7";    
static    char str_vapour[]		= "La Vapeur-8";    
static    char str_flutter[]		= "Flutter-9";
static    char str_mekagon[]		= "Mekagon-0";

static    char str_andy[]		= "andy johnson's";
static    char str_version[]		= "2004b";

static char str_choosemonster[]     = "Choisissez un monstre:";
static char str_hero[]     = "H\351ros";

static char str_tank[]     = "Char";
static char str_helo[]     = "H\351lico";
static char str_maser[]     = "Maser";
static char str_hunter[]     = "Hunter";
static char str_launcher[]     = "Lanceur";
static char str_fighter[]     = "Chasseur";
static char str_bomber[]     = "Bombardier";
static char str_mechag[]     = "MechaG";

static char str_googelondest[] = "Googelon a d\351truit";
static char str_vapourdest[] = "La Vapeur a d\351truit";
static char str_techsdest[] = "Techs a d\351truit";
static char str_flutterdest[] = "Flutter a d\351truit";
static char str_mekagondest[] = "Mekagon a d\351truit";


static char str_nothing[] = "...rien";
static char str_monstersdestroyed[] = "Les monstres ont d\351truit"; 

static char str_victory[] = "Victoire!  Points:";
static char str_citydestroyed[] = "est d\351truite!";
static char str_bonus[] = "Bonus:";
static char str_buildings[] = "b\342timents";
static char str_difficulty[] = "Difficult\351";
static char * str_difficulties[] = {"facile", "normal", "difficile"};
static char str_combo[] = "combo";
static char str_startcity[] = "Ville";
static char str_mode[] = "Mode";
static char str_campaign[] = "campagne";
static char str_survival[] = "survie";
static char str_wave[] = "vague";
static char str_speed[] = "vitesse";
static char str_shield[] = "bouclier";
static char str_boss[] = "MechaG g\351ant!";
static char str_choosekeys[] = "Choix des touches";
static char str_spacekey[] = "espace";
static char str_arrows[] = "fl\350ches";
static char str_keyshelp1[] = "Entr\351e: changer  Echap: retour";
static char str_keyshelp2[] = "Retour arri\350re: touches d'origine";
static char * str_actions[NUMACTIONS] = {"Avancer", "Reculer", "Gauche", "Droite",
	"Attaquer", "Sp\351cial", "Viser haut", "Viser bas", "Vue haut", "Vue bas",
	"Vue gauche", "Vue droite", "Carte +", "Carte -",
	"Pause", "D\351tail", "Son", "Musique", "Mini-carte"};

#else

/* Default language is english */

static    char str_energy[]		= "energy:";
static    char str_paused[]		= "<p>aused";
static    char str_grabbed[]	= "<g>rabbed";
/**********************************************/
static    char str_score[]	= "score";
static    char str_highscores[]	= "Highscores";
static    char str_none[]	= "none";

/***********************************************/
static    char str_views[]	= "Views:";
static    char str_views1[]	= "-Monster";
static    char str_views2[]	= "-Overview";
static    char str_views3[]	= "-Army";

static    char onstring[]		= " (ON)";
static    char offstring[]		= " (OFF)";
static    char linstring[]		= " (VEC)";
static    char lowstring[]		= " (LOW)";
static    char medstring[]		= " (MED)";
static    char highstring[]		= " (HIGH)";
static    char unavailablestring[] 	= " ( - )";

static    char str_mouse_keys[]		= "arrows";
static    char str_shoot[]		= "left btn/x";
static    char str_az[]		    = "a z";

static    char str_grab[]		= "-PtGrab";
/* static    char videoEnglish[]	= "-3D"; */

static    char str_rotate[]		= "- Rotate Overview";
static    char str_ijkl[]		= "ijkl";
static    char str_showcase[]	= "-Help";

static    char str_pause[]		= "-Pause";
static    char str_detail[]		= "-Detail";
static    char str_sound[]		= "-Sound";
static    char str_music[]		= "-Music";

static    char str_controls[]		= "-Controls:";
static    char str_options[]		= "-Options:";
static    char str_move[]		    = "-Move";
static    char str_attack[]		    = "-Attack";
static    char str_tilthead[]		= "-Tilt Head";

static    char str_space[]		= "Press the spacebar to begin";

static    char str_googelon[]	= "Googelon-6";    
static    char str_techs[]		= "Techs-7";    
static    char str_vapour[]		= "The Vapour-8";    
static    char str_flutter[]		= "Flutter-9";
static    char str_mekagon[]		= "Mekagon-0";

static    char str_andy[]		= "andy johnson's";
static    char str_version[]		= "2004b";

static char str_choosemonster[]     = "Choose your monster:";
static char str_hero[]     = "Hero";

static char str_tank[]     = "Tank";
static char str_helo[]     = "Helo";
static char str_maser[]     = "Maser";
static char str_hunter[]     = "Hunter";
static char str_launcher[]     = "Launcher";
static char str_fighter[]     = "Fighter";
static char str_bomber[]     = "Bomber";
static char str_mechag[]     = "MechaG";

static char str_googelondest[] = "Googelon destroyed";
static char str_vapourdest[] = "The Vapour destroyed";
static char str_techsdest[] = "Techs destroyed";
static char str_flutterdest[] = "Flutter destroyed";
static char str_mekagondest[] = "Mekagon destroyed";

static char str_nothing[] = "...nothing";
static char str_monstersdestroyed[] = "Monsters destroyed";

static char str_victory[] = "Victory!  Score:";
static char str_citydestroyed[] = "destroyed!";
static char str_bonus[] = "Bonus:";
static char str_buildings[] = "buildings";
static char str_difficulty[] = "Difficulty";
static char * str_difficulties[] = {"easy", "normal", "hard"};
static char str_combo[] = "combo";
static char str_startcity[] = "City";
static char str_mode[] = "Mode";
static char str_campaign[] = "campaign";
static char str_survival[] = "survival";
static char str_wave[] = "wave";
static char str_speed[] = "speed";
static char str_shield[] = "shield";
static char str_boss[] = "Giant MechaG!";
static char str_choosekeys[] = "Choose the keys";
static char str_spacekey[] = "space";
static char str_arrows[] = "arrows";
static char str_keyshelp1[] = "Enter: change   Esc: back";
static char str_keyshelp2[] = "Backspace: original keys";
static char * str_actions[NUMACTIONS] = {"Forward", "Backward", "Left", "Right",
	"Attack", "Special", "Aim up", "Aim down", "View up", "View down",
	"View left", "View right", "Map +", "Map -",
	"Pause", "Detail", "Sound", "Music", "Mini-map"};
#endif


#endif
