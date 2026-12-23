/**********************************************************/
/*   Every text of the game, in one line for each: name,  */
/*   then Spanish, French and English. T(name) gives the  */
/*   text in the language chosen by the player            */
/*                                                        */
/*   The accented letters are Latin-1 characters written  */
/*   in octal; font.c must have a glyph for them          */
/**********************************************************/

#ifndef LANGUAGE_H
#define LANGUAGE_H

#define TEXTS(TEXT) \
    TEXT(energy, "energia:", "\351nergie:", "energy:") \
    TEXT(paused, "<p>ausado", "<p>ause", "<p>aused") \
    TEXT(grabbed, "en<g>anchado", "<g> souris", "<g>rabbed") \
    TEXT(score, "puntos", "points", "score") \
    TEXT(highscores, "Mejores Puntuaciones", "Meilleurs scores", "Highscores") \
    TEXT(none, "ninguno", "aucun", "none") \
    TEXT(views, "Vistas:", "Vues:", "Views:") \
    TEXT(views1, "-Monstruo", "-Monstre", "-Monster") \
    TEXT(views2, "-Aerea", "-A\351rienne", "-Overview") \
    TEXT(views3, "-Ejercito", "-Arm\351e", "-Army") \
    TEXT(onstring, " (ON)", " (ON)", " (ON)") \
    TEXT(offstring, " (OFF)", " (OFF)", " (OFF)") \
    TEXT(linstring, " (VEC)", " (VEC)", " (VEC)") \
    TEXT(lowstring, " (BAJO)", " (BAS)", " (LOW)") \
    TEXT(medstring, " (MEDIO)", " (MOYEN)", " (MED)") \
    TEXT(highstring, " (ALTO)", " (HAUT)", " (HIGH)") \
    TEXT(unavailablestring, " ( - )", " ( - )", " ( - )") \
    TEXT(mouse_keys, "raton/flechas", "fl\350ches", "arrows") \
    TEXT(grab, "-PtGrab", "-PtGrab", "-PtGrab") \
    TEXT(rotate, "- Rotar Vista", "- Tourner la vue", "- Rotate Overview") \
    TEXT(showcase, "-Ayuda", "-Aide", "-Help") \
    TEXT(pause, "-Pausa", "-Pause", "-Pause") \
    TEXT(detail, "-Grafic", "-D\351tail", "-Detail") \
    TEXT(sound, "-Sonido", "-Son", "-Sound") \
    TEXT(music, "-Musica", "-Musique", "-Music") \
    TEXT(controls, "-Control:", "-Commandes:", "-Controls:") \
    TEXT(options, "-Opciones:", "-Options:", "-Options:") \
    TEXT(move, "-Mover", "-Bouger", "-Move") \
    TEXT(attack, "-Ataque", "-Attaquer", "-Attack") \
    TEXT(tilthead, "-Inclinacion", "-Viser", "-Tilt Head") \
    TEXT(space, "Pulsa espacio para empezar", "Appuyez sur espace", "Press the spacebar to begin") \
    TEXT(googelon, "Googelon-6", "Googelon-6", "Googelon-6") \
    TEXT(techs, "Techs-7", "Techs-7", "Techs-7") \
    TEXT(vapour, "El Vapor-8", "La Vapeur-8", "The Vapour-8") \
    TEXT(flutter, "Flutter-9", "Flutter-9", "Flutter-9") \
    TEXT(mekagon, "Mekagon-0", "Mekagon-0", "Mekagon-0") \
    TEXT(arachna, "Arachna-5", "Arachna-5", "Arachna-5") \
    TEXT(vermis, "Vermis-4", "Vermis-4", "Vermis-4") \
    TEXT(andy, "andy johnson's", "andy johnson's", "andy johnson's") \
    TEXT(version, "2004b", "2004b", "2004b") \
    TEXT(choosemonster, "Elige tu monstruo:", "Choisissez un monstre:", "Choose your monster:") \
    TEXT(hero, "Heroe", "H\351ros", "Hero") \
    TEXT(tank, "Tanque", "Char", "Tank") \
    TEXT(helo, "Helo", "H\351lico", "Helo") \
    TEXT(maser, "Maser", "Maser", "Maser") \
    TEXT(hunter, "Caza", "Hunter", "Hunter") \
    TEXT(launcher, "Lazadera", "Lanceur", "Launcher") \
    TEXT(fighter, "Fragata", "Chasseur", "Fighter") \
    TEXT(bomber, "Bomber", "Bombardier", "Bomber") \
    TEXT(mechag, "MechaG", "MechaG", "MechaG") \
    TEXT(googelondest, "Googelon destruyo", "Googelon a d\351truit", "Googelon destroyed") \
    TEXT(vapourdest, "El Vapor destruyo", "La Vapeur a d\351truit", "The Vapour destroyed") \
    TEXT(techsdest, "Techs destruyo", "Techs a d\351truit", "Techs destroyed") \
    TEXT(flutterdest, "Flutter destruyo", "Flutter a d\351truit", "Flutter destroyed") \
    TEXT(mekagondest, "Mekagon destruyo", "Mekagon a d\351truit", "Mekagon destroyed") \
    TEXT(arachnadest, "Arachna destruyo", "Arachna a d\351truit", "Arachna destroyed") \
    TEXT(vermisdest, "Vermis destruyo", "Vermis a d\351truit", "Vermis destroyed") \
    TEXT(nothing, "...nada", "...rien", "...nothing") \
    TEXT(monstersdestroyed, "los monstruos destruyeron", "Les monstres ont d\351truit", "Monsters destroyed") \
    TEXT(victory, "Victoria!  Puntos:", "Victoire!  Points:", "Victory!  Score:") \
    TEXT(citydestroyed, "destruida!", "est d\351truite!", "destroyed!") \
    TEXT(medal_bronze, "Medalla de bronce", "M\351daille de bronze", "Bronze medal") \
    TEXT(medal_silver, "Medalla de plata", "M\351daille d'argent", "Silver medal") \
    TEXT(medal_gold, "Medalla de oro", "M\351daille d'or", "Gold medal") \
    TEXT(bonus, "Bonus:", "Bonus:", "Bonus:") \
    TEXT(buildings, "edificios", "b\342timents", "buildings") \
    TEXT(difficulty, "Dificultad", "Difficult\351", "Difficulty") \
    TEXT(difficulty_easy, "facil", "facile", "easy") \
    TEXT(difficulty_normal, "normal", "normal", "normal") \
    TEXT(difficulty_hard, "dificil", "difficile", "hard") \
    TEXT(combo, "combo", "combo", "combo") \
    TEXT(startcity, "Ciudad", "Ville", "City") \
    TEXT(mode, "Modo", "Mode", "Mode") \
    TEXT(continuegame, "Continuar", "Continuer", "Continue") \
    TEXT(oneplayer, "1 jugador", "1 joueur", "1 player") \
    TEXT(coop, "Equipo", "Equipe", "Team") \
    TEXT(duel, "Duelo", "Duel", "Duel") \
    TEXT(ally, "Aliado", "Alli\351", "Ally") \
    TEXT(chooseally, "Elige tu aliado:", "Choisissez un alli\351 :", "Choose your ally:") \
    TEXT(choosesecond, "El jugador 2 elige:", "Au joueur 2 de choisir :", "Player 2 chooses:") \
    TEXT(player2, "Jugador 2", "Joueur 2", "Player 2") \
    TEXT(duelwon, "El jugador %d gana! %d - %d", "Le joueur %d gagne ! %d - %d", "Player %d wins! %d - %d") \
    TEXT(duohelp1, "1: flechas, enter: ataque", "1 : fl\350ches, entr\351e : tir", "1: arrows, enter: fire") \
    TEXT(duohelp2, "l golpe  , esquivar", "l coup  , esquive", "l strike  , dodge") \
    TEXT(duohelp3, "2: tfgh, x ataque, c, v, b", "2 : tfgh, x tir, c, v, b", "2: tfgh, x fire, c, v, b") \
    TEXT(hint_move, "Avanza: %s", "Avancez : %s", "Walk: %s") \
    TEXT(hint_turn, "Gira: %s", "Tournez : %s", "Turn: %s") \
    TEXT(hint_fire, "Ataca con %s", "Attaquez avec %s", "Attack with %s") \
    TEXT(hint_buildings, "Destruye todos los edificios|para ganar la ciudad", "Rasez tous les b\342timents|pour gagner la ville", "Destroy all the buildings|to win the city") \
    TEXT(hint_vehicles, "Destruye los tanques|o apl\341stalos", "D\351truisez les chars|ou \351crasez-les", "Destroy the tanks|or crush them") \
    TEXT(hint_energy, "La energ\355a vuelve|cuando descansas", "L'\351nergie remonte|quand vous vous reposez", "Your energy comes back|when you rest") \
    TEXT(hint_strike, "%s: golpe alrededor,|sin gastar energ\355a", "%s : coup de queue,|sans perte d'\351nergie", "%s: strike around you,|it costs no energy") \
    TEXT(hint_grab, "%s: agarra un \341rbol|y luego l\341nzalo", "%s : attrapez un arbre|puis lancez-le", "%s: grab a tree,|then throw it") \
    TEXT(hint_items, "Camina sobre los objetos|que brillan", "Marchez sur les bonus|des b\342timents d\351truits", "Walk on the items|left by the buildings") \
    TEXT(hint_power, "Barra llena:|ataque especial con %s", "Jauge pleine :|attaque sp\351ciale avec %s", "The gauge is full:|special attack with %s") \
    TEXT(campaign, "campa\361a", "campagne", "campaign") \
    TEXT(survival, "supervivencia", "survie", "survival") \
    TEXT(daily, "ciudad del d\355a", "ville du jour", "city of the day") \
    TEXT(challenges, "desaf\355os", "d\351fis", "challenges") \
    TEXT(defend, "defensa", "d\351fense", "defense") \
    TEXT(ownmode, "mi ciudad", "ma ville", "my city") \
    TEXT(arenamode, "arena", "ar\350ne", "arena") \
    TEXT(calmmode, "tranquilo", "tranquille", "quiet") \
    TEXT(chronomode, "contrarreloj", "chrono", "time trial") \
    TEXT(bossesmode, "todos los jefes", "suite de boss", "boss rush") \
    TEXT(landmode, "territorio", "territoire", "territory") \
    TEXT(weekmode, "semana", "semaine", "weekly") \
    TEXT(tourmode, "mis ciudades", "mes villes", "my cities") \
    TEXT(golfmode, "golf", "golf", "golf") \
    TEXT(racemode, "carrera", "course", "race") \
    TEXT(hillmode, "rey del cerro", "roi de la colline", "king of the hill") \
    TEXT(trekmode, "expedici\363n", "exp\351dition", "expedition") \
    TEXT(warmode, "campa\361a del ej\351rcito", "campagne de l'arm\351e", "army campaign") \
    TEXT(storymode, "historia", "histoire", "story") \
    TEXT(hidemode, "escondite", "cache-cache", "hide and seek") \
    TEXT(trainingmode, "entrenamiento", "entra\356nement", "training") \
    TEXT(tourneymode, "torneo", "tournoi", "tournament") \
    TEXT(calmrule, "Sin ej\351rcito: destruye en paz", "Pas d'arm\351e : d\351truisez en paix", "No army: destroy in peace") \
    TEXT(chronorule, "Arr\341salo todo, r\341pido!", "Rasez tout, vite !", "Raze it all, fast!") \
    TEXT(newrecord, "r\351cord", "record", "record") \
    TEXT(citytime, "%s en %s", "%s en %s", "%s in %s") \
    TEXT(bossesrule, "Un jefe por ciudad, una sola vida", "Un boss par ville, une seule vie", "One boss for each city, one life") \
    TEXT(bossesdone, "%d jefes en %s", "%d boss en %s", "%d bosses in %s") \
    TEXT(landrule, "Cada edificio destruido es tuyo", "Chaque b\342timent d\351truit est \340 vous", "Each building you destroy is yours") \
    TEXT(golfrule, "Arrasa este barrio en pocos golpes", "Rasez ce quartier en peu de coups", "Raze this quarter in few strokes") \
    TEXT(golfscore, "golpes %d", "coups %d", "strokes %d") \
    TEXT(golfdone, "%d golpes, par %d", "%d coups, par %d", "%d strokes, par %d") \
    TEXT(racerule, "Cruza las puertas, en orden", "Franchissez les portes, dans l'ordre", "Go through the gates, in order") \
    TEXT(hillrule, "40 segundos solo en la cima", "40 secondes seul au sommet", "40 seconds alone on the top") \
    TEXT(trekrule, "Siete ciudades al azar, una vida", "Sept villes au hasard, une seule vie", "Seven random cities, one life") \
    TEXT(trekover, "Expedici\363n: %d/%d ciudades, %d", "Exp\351dition : %d/%d villes, %d", "Expedition: %d/%d cities, %d") \
    TEXT(warover, "Ciudades salvadas: %d/%d %s", "Villes sauv\351es : %d/%d %s", "Cities saved: %d/%d %s") \
    TEXT(warstudy, "Investigaci\363n", "Recherche", "Research") \
    TEXT(storyname0, "El despertar", "Le r\351veil", "The awakening") \
    TEXT(storyname1, "La caza", "La chasse", "The hunt") \
    TEXT(storyname2, "La trampa", "Le pi\350ge", "The trap") \
    TEXT(storyname3, "El coloso", "Le colosse", "The colossus") \
    TEXT(storyname4, "El taller", "Le chantier", "The yard") \
    TEXT(storyname5, "La carrera", "La course", "The race") \
    TEXT(storyname6, "El laboratorio", "Le laboratoire", "The laboratory") \
    TEXT(storyname7, "El general", "Le g\351n\351ral", "The general") \
    TEXT(storyname8, "El asedio", "Le si\350ge", "The siege") \
    TEXT(storyname9, "La isla", "L'\356le", "The island") \
    TEXT(storyname10, "La venganza", "La vengeance", "The revenge") \
    TEXT(storyfirst0, "Algo dorm\355a bajo la ciudad. Nuestras perforaciones lo han despertado.", "Quelque chose dormait sous la ville. Nos forages l'ont r\351veill\351.", "Something slept under the city. Our drilling has woken it up.") \
    TEXT(storyfirst1, "Tanques al frente. Que nadie vuelva sin su cabeza.", "Les chars devant. Que personne ne revienne sans sa t\352te.", "Tanks in front. Nobody comes back without its head.") \
    TEXT(storyfirst2, "Lo han atra\355do aqu\355 a prop\363sito. Es una trampa!", "Ils l'ont attir\351 ici expr\350s. C'est un pi\350ge !", "They have lured it here on purpose. It is a trap!") \
    TEXT(storyfirst3, "Suelten nuestra m\341quina m\341s grande. Yo invito al caf\351.", "L\342chez notre plus grosse machine. J'offre le caf\351.", "Release our biggest machine. The coffee is on me.") \
    TEXT(storyfirst4, "Construyen un robot con su propio esqueleto como modelo. Hay que pararlos.", "Ils construisent un robot sur le mod\350le de son squelette. Il faut les arr\352ter.", "They are building a robot copied from its skeleton. They must be stopped.") \
    TEXT(storyfirst5, "En dos minutos llegan los bombarderos. Que se divierta mientras tanto.", "Dans deux minutes, les bombardiers arrivent. Qu'il s'amuse en attendant.", "In two minutes the bombers arrive. Let it have fun until then.") \
    TEXT(storyfirst6, "Me han quitado el laboratorio. Me escondo; s\363lo me queda esta radio.", "Ils ont ferm\351 mon laboratoire. Je me cache ; il ne me reste que cette radio.", "They have closed my laboratory. I am hiding; this radio is all I have.") \
    TEXT(storyfirst7, "Cincuenta m\341quinas perdidas! Voy yo. Preparen mi tanque y mi gorra.", "Cinquante machines perdues ! J'y vais moi-m\352me. Mon char, et ma casquette.", "Fifty machines lost! I am going myself. My tank, and my cap.") \
    TEXT(storyfirst8, "He encontrado de d\363nde vienes: una isla, al este. Te esperan los tuyos.", "J'ai trouv\351 d'o\371 tu viens : une \356le, \340 l'est. Les tiens t'y attendent.", "I have found where you come from: an island in the east. Your kind is waiting there.") \
    TEXT(storyfirst9, "Un \372ltimo guardi\341n cierra el puerto. Despu\351s, el mar.", "Un dernier gardien ferme le port. Apr\350s, c'est la mer.", "One last guardian closes the harbour. After that, the sea.") \
    TEXT(storyfirst10, "No lo hagas... Hay gente ah\355 abajo. A\372n puedes marcharte.", "Ne fais pas \347a... Il y a des gens, l\340-dessous. Tu peux encore partir.", "Do not do this... There are people down there. You can still leave.") \
    TEXT(storysecond0, "Un animal grande, doctora. Lo cazaremos antes de la cena.", "Un gros animal, docteur. Nous l'aurons avant le d\356ner.", "A big animal, doctor. We will have it before dinner.") \
    TEXT(storysecond1, "Escucha las sirenas... Le hacen da\361o. Por eso las rompe.", "Il entend les sir\350nes... Elles lui font mal. C'est pour \347a qu'il les brise.", "It hears the sirens... They hurt it. That is why it breaks them.") \
    TEXT(storysecond2, "Por fin una buena idea, doctora: la m\355a. Cierren el c\355rculo.", "Enfin une bonne id\351e, docteur : la mienne. Refermez le cercle.", "A good idea at last, doctor: mine. Close the circle.") \
    TEXT(storysecond3, "Esa m\341quina... usa las se\361ales que grab\351. Me robaron mi trabajo.", "Cette machine... elle utilise mes enregistrements. Ils ont vol\351 mon travail.", "That machine... it uses my recordings. They have stolen my work.") \
    TEXT(storysecond4, "De qu\351 lado est\341 usted, doctora?", "De quel c\364t\351 \352tes-vous, docteur ?", "Whose side are you on, doctor?") \
    TEXT(storysecond5, "Dos minutos... Corre! Abre un camino entre las casas!", "Deux minutes... Cours ! Ouvre un passage entre les immeubles !", "Two minutes... Run! Open a way between the buildings!") \
    TEXT(storysecond6, "Encuentren a la doctora. Y a su mascota.", "Trouvez-moi le docteur. Et son animal de compagnie.", "Find me the doctor. And that pet of hers.") \
    TEXT(storysecond7, "Sin \351l, el ej\351rcito no sabr\341 qu\351 hacer. Es ahora o nunca.", "Sans lui, l'arm\351e ne saura plus quoi faire. C'est maintenant ou jamais.", "Without him, the army will not know what to do. It is now or never.") \
    TEXT(storysecond8, "Todo lo que rueda, vuela o flota: aqu\355, ahora mismo!", "Tout ce qui roule, vole ou flotte : ici, tout de suite !", "Everything which rolls, flies or floats: here, right now!") \
    TEXT(storysecond9, "Se va? No... Nadie se va sin mi permiso!", "Il s'en va ? Non... Personne ne part sans ma permission !", "It is leaving? No... Nobody leaves without my permission!") \
    TEXT(storysecond10, "Defiendan la capital. Hasta el \372ltimo ladrillo.", "D\351fendez la capitale. Jusqu'\340 la derni\350re brique.", "Defend the capital. To the last brick.") \
    TEXT(storyradio0, "No ataca: tiene hambre!", "Il n'attaque pas : il a faim !", "It is not attacking: it is hungry!") \
    TEXT(storyradio1, "Mis tanques! Manden m\341s!", "Mes chars ! Envoyez-en d'autres !", "My tanks! Send some more!") \
    TEXT(storyradio2, "Aguanta un poco m\341s...", "Tiens bon encore un peu...", "Hold on a little longer...") \
    TEXT(storyradio3, "V\351ncelo, coloso!", "Ecrase-le, colosse !", "Crush it, colossus!") \
    TEXT(storyradio4, "El taller est\341 fuera de la ciudad.", "Le chantier est \340 l'\351cart de la ville.", "The yard is away from the city.") \
    TEXT(storyradio5, "El tiempo pasa, lagarto.", "Le temps passe, l\351zard.", "Time is running out, lizard.") \
    TEXT(storyradio6, "Los atraes t\372, para que yo pase. Gracias.", "Tu les attires pour que je passe. Merci.", "You draw them away so that I can pass. Thank you.") \
    TEXT(storyradio7, "Ya me ves? Yo tambi\351n te veo.", "Tu me vois ? Moi aussi, je te vois.", "Do you see me? I can see you too.") \
    TEXT(storyradio8, "Sobrevive. El barco llega.", "Survis. Le bateau arrive.", "Survive. The boat is coming.") \
    TEXT(storyradio9, "Ya se oyen las olas.", "On entend d\351j\340 les vagues.", "You can already hear the waves.") \
    TEXT(storyradio10, "Ya no hay nadie en mi despacho. Ni despacho.", "Il n'y a plus personne dans mon bureau. Ni de bureau.", "There is nobody left in my office. Nor any office.") \
    TEXT(storymira, "Mira, cient\355fica", "Mira, scientifique", "Mira, scientist") \
    TEXT(storygeneral, "El general", "Le g\351n\351ral", "The general") \
    TEXT(storychoice, "10. La elecci\363n", "10. Le choix", "10. The choice") \
    TEXT(choicemira, "El barco est\341 en el puerto. Ven: te llevo a casa.", "Le bateau est au port. Viens : je te ram\350ne chez toi.", "The boat is in the harbour. Come: I am taking you home.") \
    TEXT(choicegeneral, "Huye, monstruo! La capital se reir\341 de ti toda la noche!", "Fuis, monstre ! La capitale va rire de toi toute la nuit !", "Run away, monster! The capital will laugh at you all night!") \
    TEXT(choicefollow, "Seguir a Mira hasta la isla", "Suivre Mira jusqu'\340 l'\356le", "Follow Mira to the island") \
    TEXT(choicerevenge, "Arrasar la capital", "Raser la capitale", "Raze the capital") \
    TEXT(goalraze, "Destruye %d edificios", "D\351truisez %d b\342timents", "Destroy %d buildings") \
    TEXT(goalhunt, "Destruye %d veh\355culos", "D\351truisez %d v\351hicules", "Destroy %d vehicles") \
    TEXT(goalsurvive, "Sobrevive %d segundos", "Survivez %d secondes", "Survive for %d seconds") \
    TEXT(goalboss, "Vence al coloso del ej\351rcito", "Battez le colosse de l'arm\351e", "Beat the colossus of the army") \
    TEXT(goalyard, "Destruye el taller del robot", "Rasez le chantier du robot", "Raze the yard of the robot") \
    TEXT(goalchief, "Destruye el tanque del general", "D\351truisez le char du g\351n\351ral", "Destroy the tank of the general") \
    TEXT(shortraze, "Edificios", "B\342timents", "Buildings") \
    TEXT(shorthunt, "Veh\355culos", "V\351hicules", "Vehicles") \
    TEXT(shortsurvive, "Segundos", "Secondes", "Seconds") \
    TEXT(chapterdone, "Cap\355tulo terminado", "Chapitre termin\351", "Chapter completed") \
    TEXT(chaptertime, "Demasiado tarde!", "Trop tard !", "Too late!") \
    TEXT(theend, "Fin", "Fin", "The end") \
    TEXT(endname0, "la isla", "l'\356le", "the island") \
    TEXT(endname1, "las cenizas", "les cendres", "the ashes") \
    TEXT(endmira0, "Se sumergi\363 sin mirar atr\341s. A veces, de noche, algo canta en alta mar.", "Il a plong\351 sans se retourner. Parfois, la nuit, quelque chose chante au large.", "It dived without looking back. Sometimes, at night, something sings out at sea.") \
    TEXT(endmira1, "La ciudad ha ca\355do, y \351l se ha quedado solo entre las ruinas. No era eso lo que buscaba.", "La ville est tomb\351e, et il est rest\351 seul dans les ruines. Ce n'est pas ce qu'il cherchait.", "The city has fallen, and it is alone in the ruins. That was not what it was looking for.") \
    TEXT(endgeneral0, "Informe: el enemigo se ha retirado. Victoria total. Y devu\351lvanme la gorra.", "Rapport : l'ennemi s'est retir\351. Victoire totale. Et rendez-moi ma casquette.", "Report: the enemy has withdrawn. Total victory. And give me back my cap.") \
    TEXT(endgeneral1, "Se acab\363. D\355ganle a la doctora... que ten\355a raz\363n.", "C'est fini. Dites au docteur... qu'elle avait raison.", "It is over. Tell the doctor... that she was right.") \
    TEXT(storylost, "Historia: derrotado en el cap\355tulo %d", "Histoire : vaincu au chapitre %d", "Story: beaten in chapter %d") \
    TEXT(welcomeback, "Bienvenido de nuevo!", "Content de vous revoir !", "Welcome back!") \
    TEXT(daysaway, "%d d\355as sin jugar. Un peque\361o repaso:", "%d jours sans jouer. Petit rappel :", "%d days without playing. A quick reminder:") \
    TEXT(waitinggame, "Su campa\361a le espera", "Votre campagne vous attend", "Your campaign is waiting") \
    TEXT(waitingkey, "C: continuarla", "C : la reprendre", "C: go on with it") \
    TEXT(lastreached, "\332ltima ciudad alcanzada", "Derni\350re ville atteinte", "Last city reached") \
    TEXT(recallhelp, "Otra tecla: men\372   Esc: cerrar", "Autre touche : menu   Echap : fermer", "Another key: menu   Esc: close") \
    TEXT(style_none, "normal", "normal", "normal") \
    TEXT(style_comic, "c\363mic", "bande dessin\351e", "comic") \
    TEXT(style_film, "pel\355cula vieja", "vieux film", "old film") \
    TEXT(style_neon, "ne\363n", "n\351on", "neon") \
    TEXT(entrantchooses, "Jugador %d, elige:", "Joueur %d, choisis :", "Player %d, choose:") \
    TEXT(entranttitle, "jugador", "joueur", "player") \
    TEXT(entrantstitle, "jugadores", "joueurs", "players") \
    TEXT(playerletter, "J", "J", "P") \
    TEXT(champion, "Campe\363n", "Champion", "Champion") \
    TEXT(titleswon, "T\355tulos", "Titres", "Titles") \
    TEXT(quarterfinal, "Cuartos de final", "Quarts de finale", "Quarter-finals") \
    TEXT(semifinal, "Semifinales", "Demi-finales", "Semi-finals") \
    TEXT(final, "La final, a dos victorias", "La finale, en deux victoires", "The final, first to two wins") \
    TEXT(keysarrows, "flechas y mano derecha", "fl\350ches et main droite", "arrows and right hand") \
    TEXT(keysleft, "t f g h, x para atacar", "t f g h, x pour attaquer", "t f g h, x to attack") \
    TEXT(keyscomputer, "el ordenador", "l'ordinateur", "the computer") \
    TEXT(trainingrule, "Los blancos vuelven siempre", "Les cibles reviennent toujours", "The targets always come back") \
    TEXT(damagetitle, "Da\361o en 5 s", "D\351g\342ts en 5 s", "Damage in 5 s") \
    TEXT(drillsdone, "Entrenamiento completo!", "Entra\356nement complet !", "Training completed!") \
    TEXT(drill0, "Secuencia del monstruo", "Encha\356nement du monstre", "Sequence of the monster") \
    TEXT(drill1, "Combo x2", "Combo x2", "Combo x2") \
    TEXT(drill2, "Ataque especial", "Attaque sp\351ciale", "Special attack") \
    TEXT(drill3, "Segundo ataque especial", "Seconde attaque sp\351ciale", "Second special attack") \
    TEXT(drill4, "Lanzar algo", "Lancer quelque chose", "Throw something") \
    TEXT(drill5, "Esquivar", "Esquiver", "Dodge") \
    TEXT(movestrike, "Golpe", "Coup", "Strike") \
    TEXT(movegrab, "Agarrar", "Attraper", "Grab") \
    TEXT(movefire, "Atacar", "Attaquer", "Attack") \
    TEXT(hiderule, "Un edificio es el monstruo", "Un des b\342timents est le monstre", "One building is the monster") \
    TEXT(probehot, "Est\341 muy cerca!", "Il est tout pr\350s !", "It is very near!") \
    TEXT(probewarm, "No est\341 lejos", "Il n'est pas loin", "It is not far") \
    TEXT(probecold, "Aqu\355 no hay nada", "Rien par ici", "Nothing here") \
    TEXT(hidehit, "Tocado!", "Touch\351 !", "Hit!") \
    TEXT(hidemiss, "Era un edificio de verdad!", "C'\351tait un vrai b\342timent !", "That was a real building!") \
    TEXT(hidefound, "Impactos", "Touches", "Hits") \
    TEXT(hideeaten, "Edificios ca\355dos", "B\342timents tomb\351s", "Fallen buildings") \
    TEXT(hidetime, "Tiempo", "Temps", "Time") \
    TEXT(hideshell, "Entrar: disparar", "Entr\351e : tirer", "Enter: fire") \
    TEXT(hideprobe, "Tab: sonda", "Tab : sonde", "Tab: probe") \
    TEXT(hidekeys, "Monstruo: t f g h, x come", "Monstre : t f g h, x mange", "Monster: t f g h, x eats") \
    TEXT(hidefull, "Est\341 masticando", "Il m\342che", "It is chewing") \
    TEXT(hidehungry, "Tiene hambre", "Il a faim", "It is hungry") \
    TEXT(hidewon, "Monstruo encontrado!", "Monstre trouv\351 !", "Monster found!") \
    TEXT(hideheld, "El barrio ha resistido", "Le quartier a tenu bon", "The district has held") \
    TEXT(hidelost, "El monstruo se ha comido el barrio", "Le monstre a mang\351 le quartier", "The monster has eaten the district") \
    TEXT(genetitle, "Gen", "G\350ne", "Gene") \
    TEXT(genefound, "gen", "g\350ne", "gene") \
    TEXT(secondheart, "El segundo coraz\363n late!", "Le second coeur bat !", "The second heart beats!") \
    TEXT(gene0, "ninguno", "aucun", "none") \
    TEXT(gene1, "piel dura", "peau dure", "thick skin") \
    TEXT(gene2, "hambriento", "affam\351", "hungry") \
    TEXT(gene3, "veloz", "rapide", "swift") \
    TEXT(gene4, "furioso", "furieux", "furious") \
    TEXT(gene5, "con suerte", "chanceux", "lucky") \
    TEXT(gene6, "dos corazones", "deux coeurs", "two hearts") \
    TEXT(endsseen, "Finales", "Fins", "Endings") \
    TEXT(pagehelp, "Entrar: seguir   Esc: salir", "Entr\351e : continuer   Echap : quitter", "Enter: go on   Esc: leave") \
    TEXT(study_money, "M\341s presupuesto", "Budget augment\351", "Greater budget") \
    TEXT(study_shells, "Obuses m\341s fuertes", "Obus plus puissants", "Stronger shells") \
    TEXT(study_armor, "Blindaje", "Blindage", "Armour") \
    TEXT(study_price, "Precios m\341s bajos", "Prix r\351duits", "Lower prices") \
    TEXT(goal, "Objetivo", "Objectif", "Goal") \
    TEXT(goal_raze, "arrasar todo", "tout raser", "raze it all") \
    TEXT(goal_hold, "resistir", "tenir", "hold out") \
    TEXT(goal_hunt, "25 veh\355culos", "25 v\351hicules", "25 vehicles") \
    TEXT(goal_defenses, "las defensas", "les d\351fenses", "the defenses") \
    TEXT(goalrule_raze, "Arrasa la ciudad", "Rasez la ville", "Raze the city") \
    TEXT(goalrule_hold, "Resiste hasta el final", "Tenez jusqu'au bout", "Hold out until the end") \
    TEXT(goalrule_hunt, "Destruye 25 veh\355culos", "D\351truisez 25 v\351hicules", "Destroy 25 vehicles") \
    TEXT(goalrule_defenses, "Torretas, escudos y central", "Tourelles, boucliers et centrale", "Turrets, shields and power") \
    TEXT(duration, "Duraci\363n", "Dur\351e", "Time") \
    TEXT(nolimit, "libre", "libre", "free") \
    TEXT(army, "Ej\351rcito", "Arm\351e", "Army") \
    TEXT(army_usual, "normal", "normale", "usual") \
    TEXT(army_none, "ninguno", "aucune", "none") \
    TEXT(army_few, "escaso", "r\351duite", "few") \
    TEXT(army_many, "numeroso", "nombreuse", "many") \
    TEXT(army_sky, "a\351reo", "a\351rienne", "from the air") \
    TEXT(army_ground, "terrestre", "au sol", "on the ground") \
    TEXT(tie, "Empate: %d a %d", "Egalit\351 : %d \340 %d", "A draw: %d to %d") \
    TEXT(story, "Historia", "Histoire", "Story") \
    TEXT(round, "Asalto", "Manche", "Round") \
    TEXT(arenawon, "El monstruo %d gana %d a %d !", "Le monstre %d gagne %d \340 %d !", "Monster %d wins %d to %d!") \
    TEXT(computer, "ordenador", "ordinateur", "computer") \
    TEXT(city, "Ciudad", "Ville", "City") \
    TEXT(wave, "oleada", "vague", "wave") \
    TEXT(armysends, "El ej\351rcito env\355a:", "L'arm\351e envoie :", "The army sends:") \
    TEXT(basefallen, "Base destruida: un respiro!", "Base ras\351e : un r\351pit !", "Base destroyed: some respite!") \
    TEXT(air, "aire", "air", "air") \
    TEXT(trophies, "Logros", "Succ\350s", "Trophies") \
    TEXT(achievement, "Logro", "Succ\350s", "Achievement") \
    TEXT(achievementspage, "Logros", "Succ\350s", "Achievements") \
    TEXT(statspage, "Estad\355sticas", "Statistiques", "Statistics") \
    TEXT(trophieshelp, "Flechas: p\341gina  Esc: volver", "Fl\350ches: page  Echap: retour", "Arrows: page   Esc: back") \
    TEXT(stat_games, "Partidas", "Parties", "Games") \
    TEXT(stat_time, "Tiempo de juego", "Temps de jeu", "Time played") \
    TEXT(stat_buildings, "Edificios derribados", "B\342timents ras\351s", "Buildings razed") \
    TEXT(stat_vehicles, "Veh\355culos destruidos", "V\351hicules d\351truits", "Vehicles destroyed") \
    TEXT(stat_trains, "Trenes descarrilados", "Trains d\351raill\351s", "Trains derailed") \
    TEXT(stat_cars, "Coches aplastados", "Voitures \351cras\351es", "Cars crushed") \
    TEXT(stat_bosses, "Jefes vencidos", "Boss vaincus", "Bosses beaten") \
    TEXT(stat_rivals, "Rivales vencidos", "Rivaux vaincus", "Rivals beaten") \
    TEXT(stat_cities, "Ciudades arrasadas", "Villes ras\351es", "Cities razed") \
    TEXT(stat_combo, "Mejor combo", "Meilleur combo", "Best combo") \
    TEXT(stat_best, "Mejor puntuaci\363n", "Meilleur score", "Best score") \
    TEXT(stat_favorite, "Monstruo preferido", "Monstre pr\351f\351r\351", "Favourite monster") \
    TEXT(ach_buildings, "Demoledor", "D\351molisseur", "Wrecker") \
    TEXT(ach_buildings2, "Derribar 100 edificios", "Raser 100 b\342timents", "Raze 100 buildings") \
    TEXT(ach_planner, "Urbanista", "Urbaniste", "Town planner") \
    TEXT(ach_planner2, "Derribar 1000 edificios", "Raser 1000 b\342timents", "Raze 1000 buildings") \
    TEXT(ach_scrap, "Chatarrero", "Ferrailleur", "Scrap dealer") \
    TEXT(ach_scrap2, "Destruir 200 veh\355culos", "D\351truire 200 v\351hicules", "Destroy 200 vehicles") \
    TEXT(ach_train, "Fin de trayecto", "Terminus", "End of the line") \
    TEXT(ach_train2, "Descarrilar un tren", "Faire d\351railler un train", "Derail a train") \
    TEXT(ach_bosses, "Cazagigantes", "Tueur de g\351ants", "Giant killer") \
    TEXT(ach_bosses2, "Vencer a 5 jefes", "Battre 5 boss", "Beat 5 bosses") \
    TEXT(ach_weak, "Tal\363n de Aquiles", "Talon d'Achille", "Achilles' heel") \
    TEXT(ach_weak2, "Romper el punto d\351bil de un jefe", "Casser le point faible d'un boss", "Break the weak point of a boss") \
    TEXT(ach_rivals, "Rey de los monstruos", "Roi des monstres", "King of monsters") \
    TEXT(ach_rivals2, "Vencer a 3 monstruos rivales", "Battre 3 monstres rivaux", "Beat 3 rival monsters") \
    TEXT(ach_duel, "Brazo de hierro", "Bras de fer", "Arm wrestling") \
    TEXT(ach_duel2, "Ganar un duelo de rayos", "Gagner un duel de rayons", "Win a duel of beams") \
    TEXT(ach_combo, "Efecto domin\363", "Effet domino", "Domino effect") \
    TEXT(ach_combo2, "Alcanzar el combo x5", "Atteindre le combo x5", "Reach combo x5") \
    TEXT(ach_rage, "Furioso", "Enrag\351", "Furious") \
    TEXT(ach_rage2, "Entrar en furia", "Entrer en rage", "Fly into a rage") \
    TEXT(ach_climb, "Bella vista", "Belle vue", "Nice view") \
    TEXT(ach_climb2, "Subir a lo alto de una torre", "Grimper en haut d'une tour", "Climb to the top of a tower") \
    TEXT(ach_gold, "Trabajo limpio", "Travail soign\351", "Neat job") \
    TEXT(ach_gold2, "Ganar una medalla de oro", "Gagner une m\351daille d'or", "Win a gold medal") \
    TEXT(ach_road, "Camino dif\355cil", "Chemin difficile", "The hard way") \
    TEXT(ach_road2, "Arrasar una ciudad vigilada", "Raser une ville gard\351e", "Raze a guarded city") \
    TEXT(ach_waves, "Superviviente", "Survivant", "Survivor") \
    TEXT(ach_waves2, "Llegar a la oleada 10", "Atteindre la vague 10", "Reach wave 10") \
    TEXT(ach_defense, "General", "G\351n\351ral", "General") \
    TEXT(ach_defense2, "Salvar una ciudad", "Sauver une ville", "Save a city") \
    TEXT(ach_score, "Leyenda", "L\351gende", "Legend") \
    TEXT(ach_score2, "25000 puntos en una partida", "25000 points en une partie", "25000 points in one game") \
    TEXT(ach_monsters, "Coleccionista", "Collectionneur", "Collector") \
    TEXT(ach_monsters2, "Jugar con cada monstruo", "Jouer chaque monstre", "Play every monster") \
    TEXT(ach_baby, "Familia", "Famille", "Family") \
    TEXT(ach_baby2, "Proteger un huevo hasta que se abra", "Prot\351ger un oeuf jusqu'\340 l'\351closion", "Protect an egg until it hatches") \
    TEXT(radio_1, "Algo enorme llega a la ciudad. Hu\355mos!", "Quelque chose d'\351norme entre en ville. On file !", "Something huge is entering the city. We are leaving!") \
    TEXT(radio_1b, "Han visto eso? Es m\341s grande que el monstruo!", "Vous voyez \347a ? C'est plus gros que le monstre !", "Do you see that? It is bigger than the monster!") \
    TEXT(radio_2, "Ha ca\355do... La orden era no perder ese.", "Il est tomb\351... On nous avait dit de ne pas perdre celui-l\340.", "It is down... We were told not to lose that one.") \
    TEXT(radio_2b, "Su gran m\341quina es ahora un gran cenicero.", "Leur grosse machine est devenue un gros cendrier.", "Their big machine is now a big ashtray.") \
    TEXT(radio_3, "El monstruo cojea! Ser\341 el final?", "Le monstre chancelle ! Est-ce la fin ?", "The monster is staggering! Is this the end?") \
    TEXT(radio_3b, "Respira mal. Yo tambi\351n, la verdad.", "Il respire mal. Moi aussi, \340 vrai dire.", "It is breathing badly. So am I, to be honest.") \
    TEXT(radio_4, "Se ha ido la luz. Seguimos con pilas.", "Plus de courant. Nous continuons sur piles.", "The power is out. We go on with batteries.") \
    TEXT(radio_4b, "Todo un barrio a oscuras: saquen las velas.", "Tout un quartier dans le noir : sortez les bougies.", "A whole district in the dark: get the candles.") \
    TEXT(radio_5, "El tren de las cinco no llegar\341.", "Le train de cinq heures n'arrivera pas.", "The five o'clock train will not arrive.") \
    TEXT(radio_5b, "Retrasos en la l\355nea. Y no hay l\355nea.", "Des retards sur la ligne. Et plus de ligne.", "Delays on the line. And no line any more.") \
    TEXT(radio_6, "El fuego pasa de casa en casa!", "Le feu saute de maison en maison !", "The fire jumps from house to house!") \
    TEXT(radio_6b, "Los bomberos piden que no sople nadie.", "Les pompiers demandent de ne plus souffler.", "The firemen ask everybody to stop blowing.") \
    TEXT(radio_7, "La torre cae! Mi despacho estaba all\355.", "La tour tombe ! Mon bureau \351tait l\340.", "The tower is falling! My office was there.") \
    TEXT(radio_7b, "Vista despejada desde hoy en el centro.", "Vue d\351gag\351e sur le centre, d\350s aujourd'hui.", "A clear view of the centre, from today.") \
    TEXT(radio_8, "El ej\351rcito manda todo lo que tiene.", "L'arm\351e envoie tout ce qu'elle a.", "The army is sending everything it has.") \
    TEXT(radio_8b, "Cuatro estrellas: como el hotel, ya en ruinas.", "Quatre \351toiles : comme l'h\364tel, maintenant en ruine.", "Four stars: like the hotel, now in ruins.") \
    TEXT(radio_9, "Ya no se detiene! No doy abasto!", "Il ne s'arr\352te plus ! Je n'arrive plus \340 suivre !", "It does not stop! I cannot keep up!") \
    TEXT(radio_9b, "Otra, y otra, y otra m\341s!", "Encore un, et un autre, et un autre !", "One more, and another, and another!") \
    TEXT(radio_10, "Se ha comido una vaca. Cruda.", "Il a mang\351 une vache. Crue.", "It ate a cow. Raw.") \
    TEXT(radio_10b, "Los ganaderos piden un seguro para monstruos.", "Les \351leveurs r\351clament une assurance monstre.", "The farmers want a monster insurance.") \
    TEXT(radio_11, "Quedan cinco edificios. Uno es el nuestro.", "Il reste cinq immeubles. Dont le n\364tre.", "Five buildings are left. One is ours.") \
    TEXT(radio_11b, "Casi no queda nada que contar. Ni desde d\363nde.", "Presque plus rien \340 raconter. Ni d'o\371 le raconter.", "Almost nothing left to tell. Nor a place to tell it.") \
    TEXT(radio_12, "Media ciudad en el suelo. La otra mitad reza.", "La moiti\351 de la ville est \340 terre. L'autre prie.", "Half of the city is down. The other half prays.") \
    TEXT(radio_12b, "Vamos por la mitad, para quien lleve la cuenta.", "On en est \340 la moiti\351, pour ceux qui comptent.", "We are halfway, for those who count.") \
    TEXT(radio_13, "Un primer edificio cae. Qu\351dense con nosotros.", "Un premier immeuble tombe. Restez avec nous.", "A first building falls. Stay with us.") \
    TEXT(radio_13b, "Empieza fuerte. Pasamos al tiempo... no, mejor no.", "\307a commence fort. La m\351t\351o... non, plus tard.", "A strong start. The weather... no, later.") \
    TEXT(radio_14, "El monstruo parece pensar. Da a\372n m\341s miedo.", "Le monstre semble r\351fl\351chir. C'est encore pire.", "The monster seems to think. That is even worse.") \
    TEXT(radio_14b, "Todo en calma. Pongamos algo de m\372sica.", "Tout est calme. Un peu de musique ?", "All is quiet. Some music?") \
    TEXT(general_easy, "General Bigote", "G\351n\351ral Moustache", "General Whiskers") \
    TEXT(general_normal, "General Volkov", "G\351n\351ral Volkov", "General Volkov") \
    TEXT(general_hard, "Coronela Acero", "Colonelle Acier", "Colonel Steel") \
    TEXT(deputy, "Sargento Pluma", "Adjudant Plume", "Sergeant Feather") \
    TEXT(chiefcomes, "Ya basta. Voy yo mismo.", "Assez. J'y vais moi-m\352me.", "Enough. I am coming myself.") \
    TEXT(chiefdown, "Retirada! Mi gorra! D\363nde est\341 mi gorra?", "Retraite ! Ma casquette ! O\371 est ma casquette ?", "Retreat! My cap! Where is my cap?") \
    TEXT(chiefaway, "El jefe est\341 en el hospital. Que cada uno haga lo que pueda.", "Le chef est \340 l'h\364pital. Chacun fait ce qu'il peut.", "The chief is in hospital. Everybody do what you can.") \
    TEXT(tactic_armour, "Los blindados delante. Que ruede el acero.", "Les blind\351s devant. Que l'acier roule.", "Armour in front. Let the steel roll.") \
    TEXT(tactic_air, "Olviden el suelo. Hoy atacamos desde el cielo.", "Oubliez le sol. Aujourd'hui, on frappe du ciel.", "Forget the ground. Today we strike from the sky.") \
    TEXT(tactic_snipers, "Los m\341seres, de lejos. Que no se acerque.", "Les masers, de loin. Qu'il n'approche pas.", "Masers, from afar. Keep it at a distance.") \
    TEXT(tactic_packs, "En grupo. Nadie ataca solo.", "En meute. Personne n'attaque seul.", "In packs. Nobody attacks alone.") \
    TEXT(tactic_trap, "Silencio. D\351jenlo entrar.", "Silence radio. Laissez-le entrer.", "Radio silence. Let it come in.") \
    TEXT(general_trap, "Ahora! Todos a la vez!", "Maintenant ! Tous ensemble !", "Now! All together!") \
    TEXT(general_bossdown, "Saben lo que costaba esa m\341quina?", "Vous savez combien co\373tait cette machine ?", "Do you know what that machine cost?") \
    TEXT(general_losses, "Mis tanques? D\363nde est\341n mis tanques?", "Mes chars ? O\371 sont mes chars ?", "My tanks? Where are my tanks?") \
    TEXT(general_losses2, "Me tomo esto como algo personal.", "J'en fais une affaire personnelle.", "This is personal now.") \
    TEXT(general_kill, "Est\341 herido. Ac\341benlo!", "Il est bless\351. Achevez-le !", "It is wounded. Finish it!") \
    TEXT(net, "Atrapado! Gira a los lados", "Pris au filet ! Tournez \340 gauche et \340 droite", "Netted! Turn left and right") \
    TEXT(spotted, "Te ilumina un helic\363ptero!", "Un h\351licopt\350re vous \351claire !", "A helicopter lights you up!") \
    TEXT(mine, "Una mina!", "Une mine !", "A mine!") \
    TEXT(pit, "En un foso! Gira a los lados", "Dans une fosse ! Tournez \340 gauche et \340 droite", "In a pit! Turn left and right") \
    TEXT(trapgone, "Trampa destruida", "Pi\350ge d\351truit", "Trap destroyed") \
    TEXT(sitedown, "Taller destruido!", "Chantier d\351truit !", "Yard destroyed!") \
    TEXT(robotsoon, "El robot est\341 casi listo", "Le robot est presque pr\352t", "The robot is almost ready") \
    TEXT(robotdown, "Robot destruido!", "Robot d\351truit !", "Robot destroyed!") \
    TEXT(robotstart, "Construimos nuestro propio gigante. Defiendan el taller.", "Nous construisons notre g\351ant. Prot\351gez le chantier.", "We are building our own giant. Protect the yard.") \
    TEXT(robotready, "El robot sale. A cada cual su monstruo.", "Le robot sort. A chacun son monstre.", "The robot is leaving. To each his own monster.") \
    TEXT(fake, "Un tanque inflable...", "Un char gonflable...", "An inflatable tank...") \
    TEXT(armoured, "Tren blindado en camino", "Un train blind\351 arrive", "An armoured train is coming") \
    TEXT(glossary, "Glosario", "Glossaire", "Glossary") \
    TEXT(gloss_unknown, "Todav\355a no te has cruzado con \351l.", "Vous ne l'avez pas encore rencontr\351.", "You have not met it yet.") \
    TEXT(gloss_attack, "Ataque", "Attaque", "Attack") \
    TEXT(gloss_strength, "Resistencia", "R\351sistance", "Strength") \
    TEXT(gloss_points, "Puntos", "Points", "Points") \
    TEXT(gloss_tipname, "Consejo", "Conseil", "Advice") \
    TEXT(gloss_weak, "Punto d\351bil: por descubrir", "Point faible : \340 d\351couvrir", "Weak point: still to find") \
    TEXT(glosshelp, "Flechas: otro   g: monstruos   Esc: volver", "Fl\350ches : autre   g : monstres   Echap : retour", "Arrows: other   g: monsters   Esc: back") \
    TEXT(glossname_boat, "Lancha patrullera", "Patrouilleur", "Patrol boat") \
    TEXT(glossname_airship, "Dirigible", "Dirigeable", "Airship") \
    TEXT(glossname_decoy, "Cami\363n se\361uelo", "Camion leurre", "Decoy truck") \
    TEXT(glossname_armoured, "Tren blindado", "Train blind\351", "Armoured train") \
    TEXT(glossname_submarine, "Submarino", "Sous-marin", "Submarine") \
    TEXT(glossname_robot, "Robot pilotado", "Robot pilot\351", "Piloted robot") \
    TEXT(glossname_guard, "Tanque escudo", "Char bouclier", "Shield tank") \
    TEXT(glossname_mechanic, "Cami\363n taller", "Camion atelier", "Repair truck") \
    TEXT(glossname_spotter, "Helic\363ptero foco", "H\351licopt\350re projecteur", "Searchlight helicopter") \
    TEXT(glossname_chief, "El general en persona", "Le g\351n\351ral en personne", "The general in person") \
    TEXT(glossattack_0, "Obuses en arco", "Obus en cloche", "Shells in an arc") \
    TEXT(glossattack_1, "Rayo continuo de cerca", "Rayon continu, de pr\350s", "Steady beam, from near") \
    TEXT(glossattack_2, "Cohetes apuntados", "Roquettes vis\351es", "Aimed rockets") \
    TEXT(glossattack_3, "Cohetes y rayo", "Roquettes et rayon", "Rockets and beam") \
    TEXT(glossattack_4, "Cohetes y rayo, desde el aire", "Roquettes et rayon, du ciel", "Rockets and beam, from the sky") \
    TEXT(glossattack_5, "Rayo o r\341fagas", "Rayon ou rafales", "Beam or bursts") \
    TEXT(glossattack_6, "Rosario de bombas", "Chapelet de bombes", "String of bombs") \
    TEXT(glossattack_7, "Cohetes muy seguidos", "Roquettes tr\350s rapproch\351es", "Rockets in quick succession") \
    TEXT(glossattack_8, "Cuatro misiles a la vez", "Quatre missiles d'un coup", "Four missiles at once") \
    TEXT(glossattack_9, "Cohetes y cargas de profundidad", "Roquettes et grenades sous-marines", "Rockets and depth charges") \
    TEXT(glossattack_10, "Una red que te inmoviliza", "Un filet qui vous immobilise", "A net which holds you") \
    TEXT(glossattack_11, "Ninguno: infla tanques falsos", "Aucune : il gonfle de faux chars", "None: it inflates false tanks") \
    TEXT(glossattack_12, "Obuses desde los vagones", "Obus tir\351s des wagons", "Shells from its cars") \
    TEXT(glossattack_13, "Rayo y cohetes", "Rayon et roquettes", "Beam and rockets") \
    TEXT(glossattack_14, "Obuses alrededor de la ciudad", "Obus, autour de la ville", "Shells, all around the city") \
    TEXT(glossattack_15, "Corre y dispara r\341fagas", "Court et tire par rafales", "Runs and fires bursts") \
    TEXT(glossattack_16, "Bombardea desde el puerto", "Bombarde depuis le port", "Bombards from the harbour") \
    TEXT(glossattack_17, "Dispara por encima de ti", "Tire au-dessus de vous", "Fires from above you") \
    TEXT(glossattack_18, "Rocas y charcos de lava", "Rochers et mares de lave", "Rocks and pools of lava") \
    TEXT(glossattack_19, "Embiste a trav\351s del hielo", "Charge \340 travers la glace", "Charges through the ice") \
    TEXT(glossattack_20, "Abanico de disparos y saltos", "Tir en \351ventail et sauts", "Fan of shots and leaps") \
    TEXT(glossattack_21, "Misiles cuando emerge", "Missiles, quand il fait surface", "Missiles, when it surfaces") \
    TEXT(glossattack_22, "Pu\361etazos y dos cohetes", "Coups de poing et deux roquettes", "Punches and two rockets") \
    TEXT(glossattack_23, "Ninguno: recibe los golpes por los dem\341s", "Aucune : il encaisse pour les autres", "None: it takes the blows for the others") \
    TEXT(glossattack_24, "Ninguno: repara a los dem\341s", "Aucune : il r\351pare les autres", "None: it repairs the others") \
    TEXT(glossattack_25, "Un foco: todos apuntan mejor", "Un projecteur : tous visent mieux", "A light: all the others aim better") \
    TEXT(glossattack_26, "Obuses pesados y refuerzos", "Obus lourds et renforts", "Heavy shells and reinforcements") \
    TEXT(glosstip_0, "No dejes de andar: caen detr\341s de ti", "Ne vous arr\352tez pas : ils tombent derri\350re vous", "Keep walking: they fall behind you") \
    TEXT(glosstip_1, "Destr\372yelo antes de que se acerque", "D\351truisez-le avant qu'il n'approche", "Destroy it before it comes near") \
    TEXT(glosstip_2, "Inclina la cabeza para alcanzarlo", "Levez la t\352te pour l'atteindre", "Tilt your head to reach it") \
    TEXT(glosstip_3, "Muy resistente: usa el ataque especial", "Tr\350s r\351sistant : gardez l'attaque sp\351ciale", "Very tough: keep your special attack") \
    TEXT(glosstip_4, "Gira despacio: qu\351date a su lado", "Il tourne lentement : restez sur son c\364t\351", "It turns slowly: stay at its side") \
    TEXT(glosstip_5, "Sale de un edificio: al\351jate y dispara", "Il sort d'un immeuble : reculez et tirez", "It comes out of a building: step back and fire") \
    TEXT(glosstip_6, "Sal de su l\355nea de vuelo", "Sortez de sa ligne de vol", "Step out of its line of flight") \
    TEXT(glosstip_7, "El primero que hay que destruir", "Le premier \340 d\351truire", "The first one to destroy") \
    TEXT(glosstip_8, "Esquiva cuando pase", "Esquivez quand il passe", "Leap aside when it passes") \
    TEXT(glosstip_9, "No te sumerjas a su lado", "Ne plongez pas pr\350s de lui", "Do not dive near it") \
    TEXT(glosstip_10, "Mu\351vete; en la red, golpea o gira", "Bougez ; sous le filet, frappez ou tournez", "Move; under the net, strike or turn") \
    TEXT(glosstip_11, "Destr\372yelo y todos se desinflan", "D\351truisez-le : tous se d\351gonflent", "Destroy it and they all deflate") \
    TEXT(glosstip_12, "Seis golpes. Al\351jate de la v\355a", "Six coups. Eloignez-vous de la voie", "Six hits. Keep away from the railway") \
    TEXT(glosstip_13, "Apunta alto y rodea", "Visez haut et tournez autour", "Aim high and walk around it") \
    TEXT(glosstip_14, "Todos sus vagones son vulnerables", "Toutes ses voitures sont vuln\351rables", "All its cars can be hurt") \
    TEXT(glosstip_15, "Esquiva cuando empieza a disparar", "Esquivez quand il commence \340 tirer", "Leap aside when it starts to fire") \
    TEXT(glosstip_16, "Ve a buscarlo, no esperes", "Allez le chercher, n'attendez pas", "Go and get it, do not wait") \
    TEXT(glosstip_17, "Apunta arriba, o espera a que baje", "Visez en l'air, ou attendez qu'elle descende", "Aim up, or wait until it comes down") \
    TEXT(glosstip_18, "Sal de los c\355rculos oscuros", "Sortez des cercles sombres", "Leave the dark circles") \
    TEXT(glosstip_19, "Ap\341rtate y golpea por detr\341s", "Ecartez-vous et touchez-le par derri\350re", "Step aside and hit it from behind") \
    TEXT(glosstip_20, "Da la vuelta cuando desaparece", "Retournez-vous quand il dispara\356t", "Turn round when it vanishes") \
    TEXT(glosstip_21, "Golp\351alo cuando emerge", "Frappez quand il est en surface", "Strike while it is on the surface") \
    TEXT(glosstip_22, "Arrasa su taller antes de que salga", "Rasez son chantier avant qu'il ne sorte", "Raze its yard before it comes out") \
    TEXT(glosstip_23, "Destr\372yelo a \351l primero", "Visez-le en premier : rien ne le prot\350ge", "Aim at it first: nothing protects it") \
    TEXT(glosstip_24, "No lo dejes detr\341s de un jefe", "Ne le laissez pas derri\350re un boss", "Do not leave it behind a boss") \
    TEXT(glosstip_25, "Derr\355balo, o sal de la luz", "Abattez-le, ou sortez de la lumi\350re", "Shoot it down, or leave the light") \
    TEXT(glosstip_26, "Sin \351l, la ciudad siguiente no tiene t\341ctica", "Sans lui, la ville suivante n'a pas de tactique", "Without him, the next city has no tactic") \
    TEXT(sandstorm, "Tormenta de arena", "Temp\352te de sable", "Sandstorm") \
    TEXT(domecracks, "La c\372pula se agrieta", "Le d\364me se fissure", "The dome cracks") \
    TEXT(domebreaks, "La c\372pula cede: entra el agua!", "Le d\364me est perc\351 : l'eau entre !", "The dome is pierced: the water comes in!") \
    TEXT(domefull, "La c\372pula est\341 inundada", "Le d\364me est noy\351", "The dome is flooded") \
    TEXT(tv_1, "%s, borrada del mapa", "%s ray\351e de la carte", "%s wiped off the map") \
    TEXT(tv_1b, "El alcalde habla de una simple corriente", "Le maire parle d'un simple courant d'air", "The mayor blames a slight draught") \
    TEXT(tv_2, "Visita sorpresa: %s", "Visite surprise: %s", "Surprise visit: %s") \
    TEXT(tv_2b, "La oficina de turismo no da abasto", "L'office du tourisme est d\351bord\351", "The tourist office is overwhelmed") \
    TEXT(tv_3, "%s: caen los precios de los pisos", "%s: l'immobilier s'effondre", "%s: house prices collapse") \
    TEXT(tv_3b, "Los pisos tambi\351n", "Les immeubles aussi", "So do the houses") \
    TEXT(tv_4, "%d edificios por reconstruir", "%d b\342timents \340 reconstruire", "%d buildings to rebuild") \
    TEXT(tv_4b, "Los alba\361iles dan las gracias al monstruo", "Les ma\347ons remercient le monstre", "The builders thank the monster") \
    TEXT(tv_5, "Un tren se ha acostado en la v\355a", "Un train s'est couch\351 sur la voie", "A train lies down on the track") \
    TEXT(tv_5b, "Se anuncia un retraso de seis meses", "On annonce un retard de six mois", "A delay of six months is expected") \
    TEXT(tv_6, "%d coches aplastados", "%d voitures aplaties", "%d cars flattened") \
    TEXT(tv_6b, "Por fin es f\341cil aparcar", "Se garer devient enfin facile", "Parking is easy at last") \
    TEXT(tv_7, "El ej\351rcito pierde %d veh\355culos", "L'arm\351e perd %d v\351hicules", "The army loses %d vehicles") \
    TEXT(tv_7b, "El general habla de un \351xito parcial", "Le g\351n\351ral parle d'un succ\350s partiel", "The general calls it a partial success") \
    TEXT(tv_8, "Un monstruo muy profesional", "Un monstre tr\350s professionnel", "A most professional monster") \
    TEXT(tv_8b, "Las empresas de derribo quieren contratarlo", "Les d\351molisseurs veulent l'embaucher", "Demolition firms want to hire it") \
    TEXT(tv_9, "El ej\351rcito no ha aparecido", "L'arm\351e n'est pas venue", "The army did not show up") \
    TEXT(tv_9b, "Se equivoc\363 de ciudad", "Elle s'est tromp\351e de ville", "It went to the wrong city") \
    TEXT(tv_10, "%s se cre\355a bien defendida", "%s se croyait bien gard\351e", "%s thought it was well guarded") \
    TEXT(tv_10b, "Los guardias estaban comiendo", "Les gardes \351taient partis d\351jeuner", "The guards were out for lunch") \
    TEXT(tv_11, "El arma secreta no ha funcionado", "L'arme secr\350te n'a pas march\351", "The secret weapon failed") \
    TEXT(tv_11b, "La garant\355a caduc\363 ayer", "La garantie expirait hier", "Its warranty ran out yesterday") \
    TEXT(tv_12, "%s ha vuelto a crecer", "Encore une pouss\351e de croissance: %s", "Another growth spurt: %s") \
    TEXT(tv_12b, "Su dietista dimite", "Son di\351t\351ticien d\351missionne", "The dietician resigns") \
    TEXT(tv_ticker1, "El tiempo: lluvia de escombros por la tarde *** Deportes: partido aplazado, el estadio ya no est\341", "M\351t\351o: pluie de gravats dans l'apr\350s-midi *** Sport: match report\351, le stade a disparu", "Weather: showers of rubble in the afternoon *** Sport: match postponed, the stadium is gone") \
    TEXT(tv_ticker2, "Tr\341fico: todas las calles cortadas, y tambi\351n las casas *** Bolsa: sube el hormig\363n", "Circulation: toutes les rues sont coup\351es, les maisons aussi *** Bourse: le b\351ton grimpe", "Traffic: all streets are cut, and so are the houses *** Markets: concrete is rising") \
    TEXT(tv_ticker3, "Cultura: el museo ahora est\341 al aire libre *** Se busca gato, color gris polvo", "Culture: le mus\351e est d\351sormais en plein air *** Perdu chat, couleur gris poussi\350re", "Arts: the museum is now open-air *** Lost: one cat, dusty grey") \
    TEXT(tv_live, "EN DIRECTO", "EN DIRECT", "LIVE") \
    TEXT(tv_help, "Intro: continuar", "Entr\351e: continuer", "Enter: go on") \
    TEXT(colorspage, "Colores", "Couleurs", "Colours") \
    TEXT(colorshelp, "Intro: elegir  Flechas  Esc: volver", "Entr\351e: choisir  Fl\350ches  Echap: retour", "Enter: choose  Arrows  Esc: back") \
    TEXT(colorwon, "ganado", "gagn\351e", "won") \
    TEXT(color_original, "Original", "Origine", "Original") \
    TEXT(color_original2, "-", "-", "-") \
    TEXT(color_silver, "Plata", "Argent", "Silver") \
    TEXT(color_silver2, "1 medalla de plata", "1 m\351daille d'argent", "1 silver medal") \
    TEXT(color_gold, "Oro", "Or", "Gold") \
    TEXT(color_gold2, "2 medallas de oro", "2 m\351dailles d'or", "2 gold medals") \
    TEXT(color_jade, "Jade", "Jade", "Jade") \
    TEXT(color_jade2, "1 desaf\355o", "1 d\351fi", "1 challenge") \
    TEXT(color_lava, "Lava", "Lave", "Lava") \
    TEXT(color_lava2, "3 desaf\355os", "3 d\351fis", "3 challenges") \
    TEXT(color_night, "Noche", "Nuit", "Night") \
    TEXT(color_night2, "5 medallas", "5 m\351dailles", "5 medals") \
    TEXT(color_ice, "Hielo", "Glace", "Ice") \
    TEXT(color_ice2, "Arrasar Base-Polaire", "Raser Base-Polaire", "Raze Base-Polaire") \
    TEXT(color_rainbow, "Arco iris", "Arc-en-ciel", "Rainbow") \
    TEXT(color_rainbow2, "Todos los desaf\355os", "Tous les d\351fis", "All challenges") \
    TEXT(color_diamond, "Diamante", "Diamant", "Diamond") \
    TEXT(color_diamond2, "8 medallas de oro", "8 m\351dailles d'or", "8 gold medals") \
    TEXT(florax, "Florax-3", "Florax-3", "Florax-3") \
    TEXT(kraken, "Kraken-k", "Kraken-k", "Kraken-k") \
    TEXT(hydrax, "Hydrax-h", "Hydrax-h", "Hydrax-h") \
    TEXT(floraxdest, "Florax destruyo", "Florax a d\351truit", "Florax destroyed") \
    TEXT(krakendest, "Kraken destruyo", "Kraken a d\351truit", "Kraken destroyed") \
    TEXT(hydraxdest, "Hydrax destruyo", "Hydrax a d\351truit", "Hydrax destroyed") \
    TEXT(regrowth, "\241Florax rebrota!", "Florax repousse !", "Florax grows again!") \
    TEXT(owncity, "Mi ciudad", "Ma ville", "My city") \
    TEXT(edit, "editar", "modifier", "edit") \
    TEXT(surenew, "Pulsa N otra vez para borrar todo", "Encore N pour tout effacer", "Press N again to clear everything") \
    TEXT(cityfull, "La ciudad est\341 llena", "La ville est pleine", "The city is full") \
    TEXT(usedroom, "Espacio", "Place", "Room") \
    TEXT(editorhelp, "Clic, Intro: poner    Clic derecho, Z: borrar    Tab, B, V: elemento", "Clic, Entr\351e : poser    Clic droit, Z : effacer    Tab, B, V : \351l\351ment", "Click, Enter: place    Right click, Z: erase    Tab, B, V: item") \
    TEXT(editorhelp2, "Flechas, clic central: moverse    + -: zoom    H: historia", "Fl\350ches, clic central : se d\351placer    + - : zoom    H : histoire", "Arrows, middle click: move    + -: zoom    H: story") \
    TEXT(editorhelp3, "S: cielo  R: nombre  C: otra ciudad  N: borrar todo    Esc: guardar y salir", "S : ciel  R : nom  C : autre ville  N : tout effacer    Echap : garder et sortir", "S: sky  R: name  C: other city  N: clear all    Esc: save and leave") \
    TEXT(name, "Nombre", "Nom", "Name") \
    TEXT(exported, "Ciudad copiada", "Ville copi\351e", "City copied") \
    TEXT(linked, "Enlace de la ciudad copiado", "Lien de la ville copi\351", "Link of the city copied") \
    TEXT(received, "recibida", "re\347ue", "received") \
    TEXT(noexport, "No se puede escribir el archivo", "Impossible d'\351crire le fichier", "The file cannot be written") \
    TEXT(imported, "Ciudad importada", "Ville import\351e", "City imported") \
    TEXT(nocity, "No es una ciudad", "Ce n'est pas une ville", "This is not a city") \
    TEXT(importtitle, "Importar una ciudad", "Importer une ville", "Import a city") \
    TEXT(nofile, "Pon los archivos .city en", "Placez les fichiers .city dans", "Put the .city files in") \
    TEXT(importhelp, "Flechas, Intro: importar   Esc: volver", "Fl\350ches, Entr\351e : importer   Echap : retour", "Arrows, Enter: import   Esc: back") \
    TEXT(editboss, "Jefe", "Boss", "Boss") \
    TEXT(automatic, "autom\341tico", "automatique", "automatic") \
    TEXT(noundo, "Nada que deshacer", "Rien \340 annuler", "Nothing to undo") \
    TEXT(editorhelp4, "U: deshacer    K: jefe    E: exportar    I: importar", "U : annuler    K : boss    E : exporter    I : importer", "U: undo    K: boss    E: export    I: import") \
    TEXT(crane, "Una gr\372a reconstruye la ciudad!", "Une grue rel\350ve la ville !", "A crane rebuilds the city!") \
    TEXT(rebuilt, "Edificio reconstruido", "Immeuble reconstruit", "Building rebuilt") \
    TEXT(cranedown, "Gr\372a destruida", "Grue d\351truite", "Crane destroyed") \
    TEXT(mod_gravity, "Gravedad baja", "Gravit\351 faible", "Low gravity") \
    TEXT(modrule_gravity, "Los obuses flotan y los objetos vuelan lejos", "Les obus flottent, ce qu'on jette va loin", "Shells float, what is thrown goes far") \
    TEXT(mod_giants, "Ej\351rcito gigante", "Arm\351e g\351ante", "Giant army") \
    TEXT(modrule_giants, "Veh\355culos enormes y el doble de fuertes", "V\351hicules \351normes et deux fois plus solides", "Huge vehicles, twice as strong") \
    TEXT(mod_tiny, "Monstruo min\372sculo", "Monstre minuscule", "Tiny monster") \
    TEXT(modrule_tiny, "R\341pido y dif\355cil de tocar, pero fr\341gil", "Vif et difficile \340 toucher, mais fragile", "Quick and hard to hit, but weak") \
    TEXT(modspage, "Modificadores", "Modificateurs", "Modifiers") \
    TEXT(modsnorank, "Sin clasificaci\363n, medallas ni logros", "Sans classement, m\351dailles ni succ\350s", "No ranking, medals nor achievements") \
    TEXT(ghost, "Fantasma", "Fant\364me", "Ghost") \
    TEXT(albumtitle, "\301lbum", "Album", "Album") \
    TEXT(albummenu, "F3-\301lbum", "F3-Album", "F3-Album") \
    TEXT(albumempty, "Ninguna foto todav\355a", "Pas encore de photo", "No picture yet") \
    TEXT(albumhow, "F2 y F3 durante una partida", "F2 et F3 pendant une partie", "F2 and F3 during a game") \
    TEXT(albumbad, "No se puede leer", "Image illisible", "Cannot be read") \
    TEXT(albumown, "Mi ciudad", "Ma ville", "My city") \
    TEXT(albumdaily, "Ciudad del d\355a", "Ville du jour", "City of the day") \
    TEXT(albumother, "Otras", "Autres", "Others") \
    TEXT(albumhelp, "Arriba, abajo: ciudad   Izq., der.: foto   Intro: grande   Esc: volver", "Haut, bas : ville   Gauche, droite : photo   Entr\351e : en grand   Echap : retour", "Up, down: city   Left, right: picture   Enter: large   Esc: back") \
    TEXT(moment_combo, "Mejor serie", "Meilleure s\351rie", "Best combo") \
    TEXT(moment_monument, "Monumento destruido", "Monument d\351truit", "Monument destroyed") \
    TEXT(moment_razed, "Ciudad arrasada", "Ville ras\351e", "City razed") \
    TEXT(moment_boss, "Jefe vencido", "Boss vaincu", "Boss defeated") \
    TEXT(captured, "Captura", "Capture", "Picture") \
    TEXT(nocapture, "No se puede escribir la captura", "Impossible d'\351crire la capture", "The picture cannot be written") \
    TEXT(item_road, "Carretera", "Route", "Road") \
    TEXT(item_water, "Agua", "Eau", "Water") \
    TEXT(item_tree, "\301rbol", "Arbre", "Tree") \
    TEXT(item_palm, "Palmera", "Palmier", "Palm tree") \
    TEXT(item_hill, "Colina", "Colline", "Hill") \
    TEXT(item_volcano, "Volc\341n", "Volcan", "Volcano") \
    TEXT(item_house, "Casa", "Maison", "House") \
    TEXT(item_food, "Restaurante", "Restaurant", "Fast food") \
    TEXT(item_office, "Oficinas", "Bureaux", "Offices") \
    TEXT(item_block, "Edificio", "Immeuble", "Building") \
    TEXT(item_tower, "Rascacielos", "Gratte-ciel", "Skyscraper") \
    TEXT(item_factory, "F\341brica", "Usine", "Factory") \
    TEXT(item_gas, "Gas", "Gaz", "Gas tank") \
    TEXT(item_cooling, "Refrigeraci\363n", "R\351acteur", "Cooling tower") \
    TEXT(item_watertower, "Dep\363sito", "Ch\342teau d'eau", "Water tower") \
    TEXT(item_monument, "Monumento", "Monument", "Monument") \
    TEXT(item_fountain, "Fuente", "Fontaine", "Fountain") \
    TEXT(item_hut, "Caba\361a", "Hutte", "Hut") \
    TEXT(item_temple, "Templo", "Temple", "Temple") \
    TEXT(item_igloo, "Igl\372", "Igloo", "Igloo") \
    TEXT(item_station, "Estaci\363n polar", "Base polaire", "Polar station") \
    TEXT(item_neon, "Torre ne\363n", "Tour n\351on", "Neon tower") \
    TEXT(item_spire, "Aguja", "Fl\350che", "Spire") \
    TEXT(item_biodome, "Biodomo", "Biod\364me", "Biodome") \
    TEXT(choosefoe, "Contra qu\351 monstruo?", "Contre quel monstre ?", "Against which monster?") \
    TEXT(defendrule, "Salva 3 edificios de 4", "Sauvez 3 b\342timents sur 4", "Save 3 buildings out of 4") \
    TEXT(turret, "Torreta", "Tourelle", "Turret") \
    TEXT(money, "Presupuesto", "Budget", "Budget") \
    TEXT(spare, "Margen", "Marge", "Margin") \
    TEXT(nomoney, "Presupuesto insuficiente", "Budget insuffisant", "Not enough money") \
    TEXT(noroom, "No hay sitio aqu\355", "Pas de place ici", "No room here") \
    TEXT(item_bridge, "Puente", "Pont", "Bridge") \
    TEXT(item_turret, "Torreta", "Tourelle", "Turret") \
    TEXT(item_generator, "Escudo", "Bouclier", "Shield") \
    TEXT(item_power, "Central", "Centrale", "Power plant") \
    TEXT(item_stilts, "Palafito", "Pilotis", "Stilt house") \
    TEXT(item_pyramid, "Pir\341mide", "Pyramide", "Pyramid") \
    TEXT(item_adobe, "Adobe", "Maison de terre", "Adobe") \
    TEXT(item_wheel, "Noria", "Grande roue", "Big wheel") \
    TEXT(item_tent, "Carpa", "Chapiteau", "Circus tent") \
    TEXT(item_carousel, "Tiovivo", "Man\350ge", "Carousel") \
    TEXT(citysaved, "Ciudad salvada! %d edificios", "Ville sauv\351e ! %d b\342timents", "City saved! %d buildings") \
    TEXT(citylost, "La ciudad est\341 perdida", "La ville est perdue", "The city is lost") \
    TEXT(weak, "Punto d\351bil: la cabeza", "Point faible : la t\352te", "Weak point: the head") \
    TEXT(weak_train, "Punto d\351bil: la locomotora", "Point faible : la locomotive", "Weak point: the engine") \
    TEXT(weak_hero, "Punto d\351bil: la cabeza", "Point faible : la t\352te", "Weak point: the head") \
    TEXT(weak_ship, "Punto d\351bil: el puente", "Point faible : la passerelle", "Weak point: the bridge") \
    TEXT(weak_ufo, "Punto d\351bil: el reactor, debajo", "Point faible : le r\351acteur, dessous", "Weak point: the reactor, below") \
    TEXT(weak_golem, "Punto d\351bil: el coraz\363n, cuando se abre", "Point faible : le coeur, quand il s'ouvre", "Weak point: the heart, when it opens") \
    TEXT(weak_breaker, "Punto d\351bil: la h\351lice, detr\341s", "Point faible : l'h\351lice, derri\350re", "Weak point: the propeller, behind") \
    TEXT(weak_neon, "Punto d\351bil: la visera", "Point faible : la visi\350re", "Weak point: the visor") \
    TEXT(weakdone, "Rayo destruido!", "Rayon d\351truit !", "Beam destroyed!") \
    TEXT(weakdone_train, "Locomotora parada!", "Locomotive arr\352t\351e !", "Engine stopped!") \
    TEXT(weakdone_hero, "R\341fagas rotas!", "Rafales bris\351es !", "Bursts broken!") \
    TEXT(weakdone_ship, "Dos torretas mudas!", "Deux tourelles muettes !", "Two turrets silenced!") \
    TEXT(weakdone_ufo, "Ya no puede subir!", "Elle ne peut plus monter !", "It cannot climb any more!") \
    TEXT(weakdone_golem, "Coraz\363n apagado!", "Coeur \351teint !", "Heart put out!") \
    TEXT(weakdone_breaker, "H\351lice rota!", "H\351lice bris\351e !", "Propeller broken!") \
    TEXT(weakdone_neon, "Ya no puede saltar!", "Il ne peut plus sauter !", "It cannot jump any more!") \
    TEXT(breakercharge, "El rompehielos carga!", "Le brise-glace charge !", "The icebreaker charges!") \
    TEXT(map, "\277Adonde vas?", "O\371 aller ?", "Where to go?") \
    TEXT(maphelp, "Flechas y Intro, o 1 y 2", "Fl\350ches et Entr\351e, ou 1 et 2", "Arrows and Enter, or 1 and 2") \
    TEXT(easyroad, "Camino tranquilo", "Route calme", "Quiet road") \
    TEXT(hardroad, "Camino vigilado", "Route gard\351e", "Guarded road") \
    TEXT(easyreward, "1 mejora", "1 am\351lioration", "1 improvement") \
    TEXT(hardreward, "2 mejoras, puntos x2, alerta 2", "2 am\351liorations, points x2, alerte 2", "2 improvements, score x2, alert 2") \
    TEXT(shielded, "Edificios protegidos: destruye el generador", "Quartier prot\351g\351 : visez le g\351n\351rateur", "Shielded: destroy the generator") \
    TEXT(powerdown, "Barrio sin electricidad", "Quartier sans \351lectricit\351", "District without power") \
    TEXT(dusk, "Atardece", "Le soir tombe", "The sun goes down") \
    TEXT(nightfalls, "De noche el ej\351rcito ve menos lejos", "La nuit : l'arm\351e voit moins loin", "Night: the army sees less far") \
    TEXT(dawn, "Amanece", "Le jour se l\350ve", "The sun rises") \
    TEXT(jointattack, "Ataque conjunto!", "Attaque combin\351e !", "Joint attack!") \
    TEXT(clubtaken, "Un poste en la mano! Golpea", "Un pyl\364ne en main : frappez", "A pylon in its hands: strike") \
    TEXT(shielddown, "Escudo destruido", "Bouclier d\351truit", "Shield destroyed") \
    TEXT(nomissiles, "Solo Mekagon tiene misiles", "Seul Mekagon a des missiles", "Only Mekagon has missiles") \
    TEXT(nojets, "Ni reactores ni Glove", "Ni r\351acteurs ni Glove", "Neither jets nor Glove") \
    TEXT(toostrong, "A\372n es demasiado fuerte", "Il est encore trop fort", "It is still too strong") \
    TEXT(escaped, "Se ha soltado", "Il s'est d\351gag\351", "It has broken free") \
    TEXT(walltaken, "Escudo improvisado! De cara a los obuses", "Bouclier de fortune ! Face aux obus", "A shield! Face the shells") \
    TEXT(wallbroken, "El escudo se rompe", "Le bouclier se brise", "The shield breaks") \
    TEXT(finishready, "Jefe agotado: ag\341rralo!", "Boss \340 bout : saisissez-le !", "The boss is weak: grab it!") \
    TEXT(finishmove, "Golpe de gracia!", "Coup de gr\342ce !", "Finishing move!") \
    TEXT(fusion, "Fusi\363n!", "Fusion !", "Fusion!") \
    TEXT(towerdown, "Torre de control destruida", "Tour de contr\364le d\351truite", "Control tower destroyed") \
    TEXT(runwaycut, "Pista cortada: menos aviones", "Piste coup\351e : moins d'avions", "Runway cut: fewer planes") \
    TEXT(goingaround, "El avi\363n no puede aterrizar", "L'avion ne peut pas se poser", "The plane cannot land") \
    TEXT(planetaken, "Un avi\363n de l\355nea! G lo lanza", "Un avion de ligne ! G le lance", "An airliner! G throws it") \
    TEXT(shipsunk, "Carguero hundido!", "Cargo coul\351 !", "Freighter sunk!") \
    TEXT(tiderises, "Sube la marea", "La mar\351e monte", "The tide is rising") \
    TEXT(tidefalls, "Baja la marea", "La mar\351e descend", "The tide is going out") \
    TEXT(boxtaken, "Un contenedor", "Un conteneur", "A container") \
    TEXT(boxred, "Contenedor rojo: explosivos!", "Conteneur rouge : explosifs !", "Red container: explosives!") \
    TEXT(guntaken, "Ca\361\363n arrancado: golpea para disparar", "Canon arrach\351 : frappez pour tirer", "Cannon torn off: strike to fire") \
    TEXT(dishtaken, "Antena arrancada: golpea para aturdir", "Antenne arrach\351e : frappez pour \351tourdir", "Dish torn off: strike to stun") \
    TEXT(gunempty, "Vac\355a: se rompe", "Plus rien : elle se casse", "Empty: it breaks") \
    TEXT(parried, "Rechazado!", "Renvoy\351 !", "Sent back!") \
    TEXT(mutation1, "Mutaci\363n: rayo largo, piel fina", "Mutation : tir plus long, peau fine", "Mutation: longer reach, thin skin") \
    TEXT(mutation2, "Mutaci\363n: piel de plomo, paso lento", "Mutation : peau de plomb, pas lent", "Mutation: skin of lead, slow steps") \
    TEXT(mutation3, "Mutaci\363n: muy r\341pido, pero fr\341gil", "Mutation : tr\350s rapide, mais fragile", "Mutation: very fast, but frail") \
    TEXT(mutation4, "Mutaci\363n: se regenera, tiro corto", "Mutation : r\351g\351n\350re, tir plus court", "Mutation: it heals, shorter reach") \
    TEXT(mutant1, "rayo largo", "long tir", "long reach") \
    TEXT(mutant2, "plomo", "plomb", "lead") \
    TEXT(mutant3, "nervios", "nerfs", "nerves") \
    TEXT(mutant4, "esponja", "\351ponge", "sponge") \
    TEXT(waste, "Residuos: tecla de comer", "D\351chets : touche manger", "Waste: the key which eats") \
    TEXT(blow1, "Trueno!", "Coup de tonnerre !", "Thunderclap!") \
    TEXT(blow2, "Aliento ardiente!", "Souffle br\373lant !", "Burning breath!") \
    TEXT(blow3, "R\341faga cruzada!", "Rafale crois\351e !", "Crossfire!") \
    TEXT(blow4, "Barrena!", "Vrille !", "Corkscrew!") \
    TEXT(blow5, "Pu\361o cohete!", "Poing-fus\351e !", "Rocket fist!") \
    TEXT(blow6, "Hilo tenso!", "Fil tendu !", "Tight thread!") \
    TEXT(blow7, "Mand\355bulas!", "M\342choires !", "Jaws!") \
    TEXT(blow8, "Savia viva!", "S\350ve vive !", "Living sap!") \
    TEXT(blow9, "Abrazo!", "\311treinte !", "Embrace!") \
    TEXT(blow10, "Tridente!", "Trident !", "Trident!") \
    TEXT(blow11, "Pu\361os de piedra!", "Poings de pierre !", "Fists of stone!") \
    TEXT(blow12, "Lluvia de seda!", "Pluie de soie !", "Rain of silk!") \
    TEXT(blow13, "C\372pula el\351ctrica!", "D\364me \351lectrique !", "Electric dome!") \
    TEXT(blow14, "Avalancha!", "Avalanche !", "Avalanche!") \
    TEXT(temper1, "Un rival te desafia!", "Un rival vous d\351fie !", "A rival challenges you!") \
    TEXT(temper2, "Este rival te tiene miedo", "Ce rival a peur de vous", "This rival is afraid of you") \
    TEXT(temper3, "Un rival se une a ti!", "Un rival se joint \340 vous !", "A rival joins you!") \
    TEXT(kongar, "Kongar-g", "Kongar-g", "Kongar-g") \
    TEXT(kongardest, "Kongar destruyo", "Kongar a d\351truit", "Kongar destroyed") \
    TEXT(chargenews, "\241Con impulso!", "Quel \351lan !", "What a run-up!") \
    TEXT(rockslide, "\241Desprendimiento!", "\311boulement !", "Rockslide!") \
    TEXT(avalanche, "\241Avalancha!", "Avalanche !", "Avalanche!") \
    TEXT(evacuation, "\241Evac\372an la ciudad!", "La ville est \351vacu\351e !", "The city is being evacuated!") \
    TEXT(evacsaved, "Habitantes a salvo: menos alerta", "Habitants sauv\351s : l'alerte baisse", "People saved: less alert") \
    TEXT(evacstopped, "Evacuaci\363n detenida: +200", "\311vacuation arr\352t\351e : +200", "Evacuation stopped: +200") \
    TEXT(damnews, "\241La presa se rompe!", "Le barrage c\350de !", "The dam breaks!") \
    TEXT(clocknews, "\241El reloj se para, y el ej\351rcito tambi\351n!", "L'horloge s'arr\352te, et l'arm\351e aussi !", "The clock stops, and so does the army!") \
    TEXT(stadiumnews, "\241La afici\363n te anima: ataque especial listo!", "Le stade vous acclame : jauge pleine !", "The crowd cheers you: gauge full!") \
    TEXT(operanews, "\241La \372ltima nota lo agrieta todo!", "La derni\350re note fissure tout !", "The last note cracks everything!") \
    TEXT(remembers, "La ciudad se acuerda: m\341s torretas", "La ville se souvient : plus de tourelles", "The city remembers: more turrets") \
    TEXT(metroopen, "El metro est\341 al descubierto", "Le m\351tro est \351ventr\351 !", "The subway is torn open!") \
    TEXT(metroderail, "\241El metro descarrila!", "Le m\351tro d\351raille !", "The subway train derails!") \
    TEXT(metrotroops, "\241Refuerzos por el metro!", "Des renforts arrivent par le m\351tro !", "Troops come out of the subway!") \
    TEXT(gloveon, "El Glove: golpes dobles", "Le Glove : coups doubl\351s", "The Glove: double blows") \
    TEXT(gloveoff, "Sin el Glove", "Sans le Glove", "Without the Glove") \
    TEXT(noroof, "Ning\372n edificio cerca", "Aucun b\342timent \340 port\351e", "No building nearby") \
    TEXT(morphax, "Morphax-l", "Morphax-l", "Morphax-l") \
    TEXT(medusar, "Medusar-j", "Medusar-j", "Medusar-j") \
    TEXT(granitor, "Granitor-n", "Granitor-n", "Granitor-n") \
    TEXT(morphaxdest, "Morphax destruyo", "Morphax a d\351truit", "Morphax destroyed") \
    TEXT(medusardest, "Medusar destruy\363", "Medusar a d\351truit", "Medusar destroyed") \
    TEXT(granitordest, "Granitor destruy\363", "Granitor a d\351truit", "Granitor destroyed") \
    TEXT(puppet, "Este veh\355culo te obedece", "Ce v\351hicule vous ob\351it", "This vehicle obeys you") \
    TEXT(stonetaken, "Las ruinas te hacen crecer", "Les ruines vous font grandir", "The ruins make you grow") \
    TEXT(cocoon, "Morphax teje su capullo", "Morphax tisse son cocon", "Morphax spins its cocoon") \
    TEXT(butterfly, "La mariposa sale !", "Le papillon s'envole !", "The butterfly comes out!") \
    TEXT(pausetitle, "Pausa", "Pause", "Paused") \
    TEXT(pause_goon, "Seguir", "Continuer", "Continue") \
    TEXT(pause_again, "Repetir la ciudad", "Recommencer la ville", "Begin the city again") \
    TEXT(pause_options, "Opciones", "Options", "Options") \
    TEXT(pause_keys, "Teclas", "Touches", "Keys") \
    TEXT(pause_leave, "Men\372 principal", "Menu principal", "Main menu") \
    TEXT(pausewhole, "Repetir la partida", "Recommencer la partie", "Begin the game again") \
    TEXT(pausesure, "Seguro? Una vez m\341s", "S\373r ? Encore une fois", "Sure? Once more") \
    TEXT(continueone, "c-Continuar (%d)", "c-Continuer (%d)", "c-Continue (%d)") \
    TEXT(savestitle, "Campa\361as", "Campagnes", "Campaigns") \
    TEXT(nosave, "lugar libre", "place libre", "free place") \
    TEXT(saveshelp, "Intro: jugar    Retroceso: suprimir", "Entr\351e : jouer    Retour arri\350re : effacer", "Enter: play    Backspace: delete") \
    TEXT(savesure, "Una vez m\341s para suprimir esta campa\361a", "Encore une fois pour effacer cette campagne", "Once more to delete this campaign") \
    TEXT(savesrule, "Si no hay lugar, se borra la m\341s antigua", "Si tout est plein, la plus ancienne s'efface", "If all are taken, the oldest one is replaced") \
    TEXT(quitask, "Salir del juego?", "Quitter le jeu ?", "Quit the game?") \
    TEXT(quitgame, "Dejar la partida?", "Quitter la partie ?", "Leave this game?") \
    TEXT(quitlose, "La partida en curso se para aqu\355", "La partie en cours s'arr\352tera l\340", "The current game will stop here") \
    TEXT(quitkeep, "La campa\361a seguir\341 en esta ciudad", "La campagne reprendra dans cette ville", "The campaign will go on in this city") \
    TEXT(quitfilm, "La repetici\363n se para aqu\355", "La rediffusion s'arr\352tera l\340", "The replay will stop here") \
    TEXT(quitmenu, "Men\372", "Menu", "Menu") \
    TEXT(quitleave, "Salir", "Quitter", "Quit") \
    TEXT(quitstay, "Seguir", "Continuer", "Continue") \
    TEXT(notower, "Ninguna torre cerca", "Aucune tour \340 port\351e", "No tower nearby") \
    TEXT(mission, "Misi\363n !", "Mission !", "Mission!") \
    TEXT(missionwon, "Misi\363n cumplida ! +1000", "Mission r\351ussie ! +1000", "Mission accomplished! +1000") \
    TEXT(missionlost, "Misi\363n fallida", "Mission manqu\351e", "Mission failed") \
    TEXT(mission_train, "Para el tren", "Arr\352ter le train", "Stop the train") \
    TEXT(mission_spare, "Guarda el edificio marcado para el final", "Garder l'immeuble marqu\351 pour la fin", "Keep the marked building for the end") \
    TEXT(mission_hunt, "Destruye veh\355culos", "D\351truire des v\351hicules", "Destroy vehicles") \
    TEXT(mission_cows, "Come vacas", "Manger des vaches", "Eat cows") \
    TEXT(mission_combo, "Haz un combo", "Faire un combo", "Make a combo") \
    TEXT(egg, "Huevo", "Oeuf", "Egg") \
    TEXT(baby, "Peque\361o", "Petit", "Little one") \
    TEXT(eggfound, "Un huevo ! Prot\351gelo", "Un oeuf ! Prot\351gez-le", "An egg! Protect it") \
    TEXT(egglost, "El huevo est\341 roto", "L'oeuf est cass\351", "The egg is broken") \
    TEXT(eggborn, "Ha nacido !", "Il est n\351 !", "It is born!") \
    TEXT(babylost, "El peque\361o ha ca\355do", "Le petit est tomb\351", "The little one has fallen") \
    TEXT(missile, "Misil ! Destruye su radar", "Missile ! D\351truisez son radar", "Missile! Destroy its radar") \
    TEXT(missilein, "Misil: %d s", "Missile : %d s", "Missile: %d s") \
    TEXT(radardown, "Radar destruido ! +500", "Radar d\351truit ! +500", "Radar destroyed! +500") \
    TEXT(missilehid, "A salvo !", "\300 l'abri !", "Safe!") \
    TEXT(quake, "Terremoto !", "S\351isme !", "Earthquake!") \
    TEXT(tornado, "Tornado !", "Tornade !", "Tornado!") \
    TEXT(eruption, "Entra en erupci\363n !", "\311ruption !", "Eruption!") \
    TEXT(rage, "Rabia", "Rage !", "Rage!") \
    TEXT(clash, "Pulsa %s r\341pido!", "Martelez la touche %s !", "Hammer the %s key!") \
    TEXT(second_googelon, "aliento de fuego", "souffle de feu", "fire breath") \
    TEXT(second_vapour, "niebla", "brume", "mist") \
    TEXT(second_techs, "rayo orbital", "tir orbital", "orbital strike") \
    TEXT(second_flutter, "ciclon", "cyclone", "cyclone") \
    TEXT(second_mekagon, "cupula electrica", "d\364me \351lectrique", "electric dome") \
    TEXT(second_arachna, "veneno", "venin", "venom") \
    TEXT(second_vermis, "arenas movedizas", "sables mouvants", "quicksand") \
    TEXT(second_florax, "jard\355n carn\355voro", "jardin carnivore", "carnivorous garden") \
    TEXT(second_kraken, "maremoto", "raz-de-mar\351e", "tidal wave") \
    TEXT(second_hydrax, "tres rayos", "trois rayons", "three rays") \
    TEXT(second_kongar, "roca rodante", "rocher roulant", "rolling boulder") \
    TEXT(second_morphax, "metamorfosis", "m\351tamorphose", "metamorphosis") \
    TEXT(second_medusar, "cr\355as explosivas", "m\351duses explosives", "exploding jellyfish") \
    TEXT(second_granitor, "cosecha de piedras", "moisson de pierres", "harvest of stones") \
    TEXT(challenge, "Desaf\355o", "D\351fi", "Challenge") \
    TEXT(challengewon, "Desaf\355o superado", "D\351fi r\351ussi", "Challenge completed") \
    TEXT(challengelost, "Desaf\355o fallido", "D\351fi manqu\351", "Challenge failed") \
    TEXT(challenge_nofire, "Sin disparar", "Sans tirer", "No firing") \
    TEXT(rule_nofire, "Destruye la ciudad sin tu arma", "Rasez la ville sans votre arme", "Raze the city without your weapon") \
    TEXT(challenge_rush, "Tres jefes", "Trois boss", "Three bosses") \
    TEXT(rule_rush, "Vence a tres jefes seguidos", "Battez trois boss \340 la suite", "Beat three bosses in a row") \
    TEXT(challenge_race, "Contrarreloj", "Contre la montre", "Time trial") \
    TEXT(rule_race, "Destruye la ciudad en 90 segundos", "Rasez la ville en 90 secondes", "Raze the city in 90 seconds") \
    TEXT(challenge_weak, "Fr\341gil", "Fragile", "Fragile") \
    TEXT(rule_weak, "Destruye la ciudad con 25 de energ\355a", "Rasez la ville avec 25 d'\351nergie", "Raze the city with 25 energy") \
    TEXT(challenge_hunt, "Cacer\355a", "Chasse", "Hunt") \
    TEXT(rule_hunt, "Destruye 25 veh\355culos en 150 segundos", "D\351truisez 25 v\351hicules en 150 secondes", "Destroy 25 vehicles in 150 seconds") \
    TEXT(challenge_siege, "Asedio", "Si\350ge", "Siege") \
    TEXT(rule_siege, "Sobrevive 2 minutos a cinco estrellas", "Survivez 2 minutes \340 cinq \351toiles", "Survive five stars for 2 minutes") \
    TEXT(speed, "velocidad", "vitesse", "speed") \
    TEXT(shield, "escudo", "bouclier", "shield") \
    TEXT(boss, "MechaG gigante!", "MechaG g\351ant!", "Giant MechaG!") \
    TEXT(boss_train, "Tren blindado!", "Train blind\351!", "Armoured train!") \
    TEXT(boss_hero, "Heroe gigante!", "H\351ros g\351ant!", "Giant hero!") \
    TEXT(boss_ship, "Acorazado!", "Cuirass\351!", "Battleship!") \
    TEXT(boss_ufo, "Platillo volante!", "Soucoupe volante!", "Flying saucer!") \
    TEXT(boss_golem, "G\363lem de lava!", "Golem de lave !", "Lava golem!") \
    TEXT(boss_breaker, "Rompehielos!", "Brise-glace !", "Icebreaker!") \
    TEXT(boss_neon, "Robot de ne\363n!", "Robot de n\351on !", "Neon robot!") \
    TEXT(bossname, "MechaG", "MechaG", "MechaG") \
    TEXT(bossname_train, "Tren", "Train", "Train") \
    TEXT(bossname_hero, "Heroe", "H\351ros", "Hero") \
    TEXT(bossname_ship, "Acorazado", "Cuirass\351", "Battleship") \
    TEXT(bossname_ufo, "Platillo", "Soucoupe", "Saucer") \
    TEXT(bossname_golem, "G\363lem", "Golem", "Golem") \
    TEXT(bossname_breaker, "Rompehielos", "Brise-glace", "Icebreaker") \
    TEXT(bossname_neon, "Robot", "Robot", "Robot") \
    TEXT(choosekeys, "Elige las teclas", "Choix des touches", "Choose the keys") \
    TEXT(evolution, "Tu monstruo evoluciona", "Votre monstre \351volue", "Your monster evolves") \
    TEXT(evolutionhelp, "Flechas y Intro, o 1 a 4", "Fl\350ches et Entr\351e, ou 1 \340 4", "Arrows and Enter, or 1 to 4") \
    TEXT(upgrade_energy, "Energ\355a m\341xima", "Energie maximale", "Maximum energy") \
    TEXT(upgrade_speed, "Velocidad", "Vitesse", "Speed") \
    TEXT(upgrade_range, "Alcance del ataque", "Port\351e d'attaque", "Attack range") \
    TEXT(upgrade_gauge, "Medidor m\341s r\341pido", "Jauge plus rapide", "Faster gauge") \
    TEXT(keys, "Teclas", "Touches", "Keys") \
    TEXT(settings, "Opciones", "Options", "Options") \
    TEXT(settingshelp, "Flechas: cambiar  Esc: volver", "Fl\350ches: changer  Echap: retour", "Arrows: change   Esc: back") \
    TEXT(yes, "si", "oui", "yes") \
    TEXT(no, "no", "non", "no") \
    TEXT(vectors, "vectorial", "vectoriel", "vectors") \
    TEXT(low, "bajo", "bas", "low") \
    TEXT(medium, "medio", "moyen", "medium") \
    TEXT(high, "alto", "haut", "high") \
    TEXT(languagename, "espa\361ol", "fran\347ais", "English") \
    TEXT(option_difficulty, "Dificultad", "Difficult\351", "Difficulty") \
    TEXT(option_detail, "Detalle", "D\351tail", "Detail") \
    TEXT(option_shade, "Sombras y reflejos", "Ombres, reflets", "Shadows") \
    TEXT(option_minimap, "Minimapa", "Mini-carte", "Mini-map") \
    TEXT(option_sound, "Sonidos", "Sons", "Sounds") \
    TEXT(option_music, "M\372sica", "Musique", "Music") \
    TEXT(option_tutorial, "Consejos", "Conseils", "Advice") \
    TEXT(option_mouse, "Rat\363n", "Souris", "Mouse") \
    TEXT(option_colors, "Daltonismo", "Daltonisme", "Color-blind") \
    TEXT(option_text, "Texto grande", "Grand texte", "Large text") \
    TEXT(option_shake, "Temblor", "Tremblements", "Shaking") \
    TEXT(option_feel, "Vibraciones", "Vibrations", "Vibration") \
    TEXT(option_slow, "C\341mara lenta", "Ralenti", "Slow motion") \
    TEXT(option_flash, "Destellos", "Eclairs", "Flashes") \
    TEXT(option_hand, "Una mano", "Une seule main", "One hand") \
    TEXT(option_style, "Estilo visual", "Style visuel", "Visual style") \
    TEXT(option_language, "Idioma", "Langue", "Language") \
    TEXT(weakshake, "suave", "faibles", "slight") \
    TEXT(attack_googelon, "Rayo recto, largo", "Rayon droit, long", "Straight, long beam") \
    TEXT(attack_vapour, "Fuego: quema al tocar", "Feu : br\373le au contact", "Fire: burns what it touches") \
    TEXT(attack_techs, "Ca\361\363n que barre el suelo", "Canon qui balaie le sol", "Gun which sweeps the ground") \
    TEXT(attack_flutter, "Rayo desde el cielo", "Rayon qui part du ciel", "Beam from the sky") \
    TEXT(attack_mekagon, "Rayo de los ojos y misiles", "Rayon des yeux et missiles", "Beam from the eyes and missiles") \
    TEXT(attack_arachna, "Rayo r\341pido", "Rayon rapide", "Quick beam") \
    TEXT(attack_vermis, "\301cido que se extiende", "Acide qui se r\351pand", "Acid which spreads") \
    TEXT(attack_florax, "Lianas que eligen solas", "Lianes qui visent seules", "Vines which aim by themselves") \
    TEXT(attack_kraken, "Tent\341culos, tambi\351n de los lagos", "Tentacules, m\352me depuis les lacs", "Tentacles, even out of the lakes") \
    TEXT(attack_hydrax, "Un rayo por cabeza, tres presas", "Un \351clair par t\352te, trois proies", "Three heads, three bolts") \
    TEXT(attack_kongar, "Golpea el suelo con los pu\361os", "Martelle le sol de ses poings", "Pounds the ground with its fists") \
    TEXT(attack_morphax, "Mand\355bulas, luego polvo que aturde", "M\342choires, puis poudre qui \351tourdit", "Jaws, then a powder which stuns") \
    TEXT(attack_medusar, "Descargas: toma los tanques", "D\351charges : prend les chars", "Shocks: takes the tanks over") \
    TEXT(attack_granitor, "Dos pu\361os de piedra", "Deux poings de pierre", "Two fists of stone") \
    TEXT(special_googelon, "Onda de choque alrededor", "Onde de choc tout autour", "Shock wave all around") \
    TEXT(special_vapour, "Tornado de fuego", "Tornade de feu", "Tornado of fire") \
    TEXT(special_techs, "Disparos en c\355rculo", "Tir tournant", "Shots in all directions") \
    TEXT(special_flutter, "R\341faga de viento", "Bourrasque devant elle", "Gust of wind in front") \
    TEXT(special_mekagon, "Salva de misiles", "Salve de missiles", "Volley of missiles") \
    TEXT(special_arachna, "Telara\361a que inmoviliza", "Toile qui immobilise", "Web which holds the vehicles") \
    TEXT(special_vermis, "Grieta en el suelo", "Faille dans le sol", "Crack in the ground") \
    TEXT(special_florax, "Zarzas hasta 5 pasos", "Ronces jusqu'\340 5 pas", "Brambles up to 5 steps") \
    TEXT(special_kraken, "Tent\341culos por todas partes", "Des tentacules tout autour", "Tentacles all around") \
    TEXT(special_hydrax, "Tormenta de rayos alrededor", "Un orage tout autour", "A thunderstorm all around") \
    TEXT(special_kongar, "Se golpea el pecho: ondas", "Se frappe la poitrine : des ondes", "Beats its chest: waves") \
    TEXT(special_morphax, "Nube de seda o de polvo", "Nuage de soie ou de poudre", "A cloud of silk or powder") \
    TEXT(special_medusar, "Tormenta el\351ctrica", "Temp\352te \351lectrique", "An electric storm") \
    TEXT(special_granitor, "Lanza todas sus piedras", "Lance toutes ses pierres", "Throws all its stones") \
    TEXT(tip_googelon, "Equilibrado: para empezar", "Equilibr\351 : pour commencer", "Balanced: to begin with") \
    TEXT(tip_vapour, "Casi invulnerable, debe acercarse", "Presque invuln\351rable, mais de pr\350s", "Almost safe, but must come near") \
    TEXT(tip_techs, "Lento y resistente, trepa", "Lent et solide, il grimpe", "Slow and solid, can climb") \
    TEXT(tip_flutter, "Vuela, pero es muy fr\341gil", "Vole, mais tr\350s fragile", "Flies, but very weak") \
    TEXT(tip_mekagon, "Potente: gasta mucho, vuela", "Puissant, co\373teux, et il vole", "Powerful, costly, and it flies") \
    TEXT(tip_arachna, "R\341pida, evita los golpes", "Vive, doit esquiver", "Quick, must dodge") \
    TEXT(tip_vermis, "Excava: bajo tierra no la tocan", "Creuse : intouchable sous terre", "Digs: nothing hurts it underground") \
    TEXT(tip_florax, "Quieta, echa ra\355ces y se cura", "Immobile : s'enracine et gu\351rit", "Still, it takes root and heals") \
    TEXT(tip_kraken, "Lento en tierra: busca el agua", "Lent sur terre : cherchez l'eau", "Slow on land: look for water") \
    TEXT(tip_hydrax, "Anda un poco y vuela sobre todo", "Avancez un peu : il s'envole", "Walk for a while, and it flies") \
    TEXT(tip_kongar, "T: el Glove. Trepa a las torres", "T : le Glove. Grimpez aux tours", "T: the Glove. Climb the towers") \
    TEXT(tip_morphax, "Come, haz un capullo y vuela", "Mangez, tissez un cocon, volez", "Eat, spin a cocoon, then fly") \
    TEXT(tip_medusar, "Flota. Toma los tanques", "Elle flotte. Prenez les chars", "It floats. Take the tanks") \
    TEXT(tip_granitor, "Las ruinas te hacen crecer", "Les ruines vous font grossir", "The ruins make you grow") \
    TEXT(sheet_speed, "Velocidad", "Vitesse", "Speed") \
    TEXT(sheet_resist, "Resistencia", "R\351sistance", "Resistance") \
    TEXT(sheet_reach, "Alcance", "Port\351e", "Reach") \
    TEXT(sheet_energy, "Aguante", "Endurance", "Stamina") \
    TEXT(sheet_attack, "Ataque", "Attaque", "Attack") \
    TEXT(sheet_special, "Especial", "Sp\351ciale", "Special") \
    TEXT(sheet_second, "Segunda", "Seconde", "Second") \
    TEXT(sheet_tip, "Consejo", "Conseil", "Advice") \
    TEXT(sheetsmenu, "f-Fichas", "f-Fiches", "f-Info") \
    TEXT(workshop, "Taller", "Atelier", "Workshop") \
    TEXT(build_speed, "Velocidad", "Vitesse", "Speed") \
    TEXT(build_turn, "Giro", "Agilit\351", "Turning") \
    TEXT(build_resist, "Resistencia", "R\351sistance", "Resistance") \
    TEXT(build_energy, "Energ\355a", "Energie", "Energy") \
    TEXT(build_red, "Rojo", "Rouge", "Red") \
    TEXT(build_green, "Verde", "Vert", "Green") \
    TEXT(build_blue, "Azul", "Bleu", "Blue") \
    TEXT(build_tint, "Intensidad", "Intensit\351", "Strength") \
    TEXT(build_reset, "Como antes (Intro)", "Tout remettre (Entr\351e)", "Reset (Enter)") \
    TEXT(built, "Monstruo modificado", "Monstre modifi\351", "Changed monster") \
    TEXT(builtnorank, "Monstruo modificado: sin clasificaci\363n, medallas ni logros", "Monstre modifi\351 : sans classement, m\351dailles ni succ\350s", "Changed monster: no ranking, medals nor achievements") \
    TEXT(buildmodes, "Campa\361a, supervivencia y mi ciudad; el color, en todas partes", "Campagne, survie et ma ville ; la couleur, partout", "Campaign, survival and my city; the color, everywhere") \
    TEXT(buildhelp, "Flechas: cambiar   Intro: jugar   Esc: volver", "Fl\350ches : changer   Entr\351e : jouer   Echap : retour", "Arrows: change   Enter: play   Esc: back") \
    TEXT(sheethelp, "Flechas  Intro: jugar  g: glosario  e: taller", "Fl\350ches  Entr\351e : jouer  g : glossaire  e : atelier", "Arrows  Enter: play  g: glossary  e: workshop") \
    TEXT(handtitle, "%d derrotas en esta ciudad", "%d \351checs dans cette ville", "%d defeats in this city") \
    TEXT(handquestion, "Quieres una ayuda?", "Un coup de pouce ?", "A helping hand?") \
    TEXT(handyes, "S\355, por favor", "Oui, merci", "Yes, please") \
    TEXT(handno, "No, gracias", "Non, merci", "No, thank you") \
    TEXT(handrule, "Un tercio menos de da\361o, refuerzos m\341s lentos", "Un tiers de d\351g\342ts en moins, renforts plus lents", "A third less damage, slower reinforcements") \
    TEXT(handmedal, "S\363lo para esta ciudad, sin medalla de oro", "Pour cette ville seulement, sans m\351daille d'or", "For this city only, without a gold medal") \
    TEXT(handgiven, "Buena suerte!", "Bonne chance !", "Good luck!") \
    TEXT(replay, "Repetici\363n", "Replay", "Replay") \
    TEXT(replaymenu, "w-Volver a ver", "w-Revoir la partie", "w-Watch it again") \
    TEXT(replayhelp, "Flechas, A Z, IJKL: c\341mara", "Fl\350ches, A Z, IJKL : cam\351ra", "Arrows, A Z, IJKL: camera") \
    TEXT(replaykeys, "1: la del juego  V: velocidad", "1 : celle du jeu  V : vitesse", "1: as played  V: speed") \
    TEXT(filmstitle, "Repeticiones recibidas", "Replays re\347us", "Replays") \
    TEXT(nofilm, "Pon los archivos .film en", "Placez les fichiers .film dans", "Put the .film files in") \
    TEXT(filmshelp, "Flechas, Intro: ver   Esc: volver", "Fl\350ches, Entr\351e : regarder   Echap : retour", "Arrows, Enter: watch   Esc: back") \
    TEXT(badfilm, "No se puede leer: otra versi\363n u otro d\355a", "Illisible : autre version, ou ville d'un autre jour", "Unreadable: other version, or other day") \
    TEXT(filmbroken, "La partida ha divergido: otra versi\363n", "Partie diff\351rente : autre version du jeu", "Not the same game: other version") \
    TEXT(filmnotalone, "No se exporta: ciudad propia o partida guardada", "Pas d'export : votre ville, ou partie reprise", "No export: own city, or saved game") \
    TEXT(videoweb, "V\355deo: solo en el navegador", "Vid\351o : dans le navigateur seulement", "Video: only in the browser") \
    TEXT(filmsmenu, "Shift+W-Archivos", "Maj+W-Fichiers", "Shift+W-Files") \
    TEXT(hourword, "Cielo", "Ciel", "Sky") \
    TEXT(asitis, "el de la ciudad", "celui de la ville", "as it is") \
    TEXT(sky_day, "d\355a", "jour", "day") \
    TEXT(sky_sunset, "atardecer", "couchant", "sunset") \
    TEXT(sky_night, "noche", "nuit", "night") \
    TEXT(sky_rain, "lluvia", "pluie", "rain") \
    TEXT(sky_snow, "nieve", "neige", "snow") \
    TEXT(sky_ash, "cenizas", "cendres", "ashes") \
    TEXT(sky_sand, "arena", "sable", "sand") \
    TEXT(sky_sea, "fondo del mar", "fond marin", "deep sea") \
    TEXT(filterword, "Filtro", "Filtre", "Filter") \
    TEXT(filter_none, "ninguno", "aucun", "none") \
    TEXT(filter_sepia, "sepia", "s\351pia", "sepia") \
    TEXT(filter_grey, "blanco y negro", "noir et blanc", "black and white") \
    TEXT(filter_comic, "c\363mic", "bande dessin\351e", "comic") \
    TEXT(filter_film, "pel\355cula vieja", "vieux film", "old film") \
    TEXT(filter_night, "visi\363n nocturna", "vision nocturne", "night vision") \
    TEXT(photohelp, "Intro: guardar la imagen   Esc: volver", "Entr\351e : garder l'image   Echap : retour", "Enter: keep the image   Esc: back") \
    TEXT(replayend, "Espacio: pausa  E: archivo  M: v\355deo  Intro: fin", "Espace : pause  E : fichier  M : vid\351o  Entr\351e : fin", "Space: pause  E: file  M: video  Enter: end") \
    TEXT(spacekey, "espacio", "espace", "space") \
    TEXT(arrows, "flechas", "fl\350ches", "arrows") \
    TEXT(keyshelp1, "Intro: cambiar  Esc: volver", "Entr\351e: changer  Echap: retour", "Enter: change   Esc: back") \
    TEXT(keyshelp2, "Retroceso: teclas originales", "Retour arri\350re: touches d'origine", "Backspace: original keys") \
    TEXT(action_forward, "Avanzar", "Avancer", "Forward") \
    TEXT(action_back, "Retroceder", "Reculer", "Backward") \
    TEXT(action_left, "Izquierda", "Gauche", "Left") \
    TEXT(action_right, "Derecha", "Droite", "Right") \
    TEXT(action_fire, "Atacar", "Attaquer", "Attack") \
    TEXT(action_special, "Especial", "Sp\351cial", "Special") \
    TEXT(action_second, "Especial 2", "Sp\351cial 2", "Special 2") \
    TEXT(action_melee, "Golpe", "Coup de queue", "Strike") \
    TEXT(action_grab, "Agarrar", "Attraper", "Grab") \
    TEXT(action_lookup, "Mirar arriba", "Viser haut", "Aim up") \
    TEXT(action_lookdown, "Mirar abajo", "Viser bas", "Aim down") \
    TEXT(action_viewup, "Vista arriba", "Vue haut", "View up") \
    TEXT(action_viewdown, "Vista abajo", "Vue bas", "View down") \
    TEXT(action_viewleft, "Vista izq.", "Vue gauche", "View left") \
    TEXT(action_viewright, "Vista der.", "Vue droite", "View right") \
    TEXT(action_zoomin, "Mapa +", "Carte +", "Map +") \
    TEXT(action_zoomout, "Mapa -", "Carte -", "Map -") \
    TEXT(action_pause, "Pausa", "Pause", "Pause") \
    TEXT(action_detail, "Detalle", "D\351tail", "Detail") \
    TEXT(action_sound, "Sonido", "Son", "Sound") \
    TEXT(action_music, "Musica", "Musique", "Music") \
    TEXT(action_minimap, "Minimapa", "Mini-carte", "Mini-map") \
    TEXT(action_climb, "Trepar", "Escalader", "Climb") \
    TEXT(action_roar, "Rugir", "Crier", "Roar") \
    TEXT(action_eat, "Devorar", "D\351vorer", "Eat") \
    TEXT(action_dodge, "Esquivar", "Esquiver", "Dodge") \
    TEXT(action_fly, "Volar, Glove", "Voler, Glove", "Fly, Glove") \
    TEXT(action_missile, "Misiles", "Missiles", "Missiles") \

enum language { LANGSPANISH, LANGFRENCH, LANGENGLISH, NUMLANGUAGES };

#define TEXTNAME(name, es, fr, en) TEXT_##name,
enum text { TEXTS(TEXTNAME) NUMTEXTS };
#undef TEXTNAME

extern int language;
extern char * texts[NUMTEXTS][NUMLANGUAGES];

#define T(name) (texts[TEXT_##name][language])

/* texts which follow each other in the list */
#define TACTION(i)	(texts[TEXT_action_forward + (i)][language])
#define TDIFFICULTY(i)	(texts[TEXT_difficulty_easy + (i)][language])

#endif
