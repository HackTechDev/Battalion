##########################################################################
# This is a slightly better Makefile than before ... but its gonna need
# an overhaul very soon as its getting out of control.
#
# Makefile for v 2004 of battalion (OpenGL/Mesa version-openAL)


# ------------------------------------------------------------


# STEP 1: CHOOSE YOUR C/C++ COMPILER HERE (e.g. DCC, cc, CC, gcc, acc)
#
# (the program should compile with no warning messages - if you
#  see a warning message please let me know about it)
# ------------------------------------------------------------
CC = cc



# STEP 2: CHOOSE WHICH GRAPHICS LIBRARIES TO COMPILE WITH:
#         MESA OR OPENGL
#
# ------------------------------------------------------------
#GLIB = -lMesaGL -lMesaGLU -lglut
# or
GLIB =  -lGL -lGLU -lglut -lX11


# STEP 3: CHOOSE WHICH OS YOU ARE RUNNING
#
#	  Uncomment next line for windows version
#
# ------------------------------------------------------------
#OS = -DWIN32


# STEP 4: IF YOU WANT OPENAL SOUND UNCOMMENT NEXT LINES
#         ELSE COMMENT THEM OUT
#
# ------------------------------------------------------------
AUDIOLIB = -lopenal -lalut
AUDIODEF = -I/usr/include/AL -DSOUND 

# STEP 5: IF YOU WANT THE SPANISH OR FRENCH VERSION UNCOMMENT ONE LINE
#         IF NO LANGUAGE IS DEFINED, THE GAME STARTS IN THE ONE OF THE SYSTEM
# ------------------------------------------------------------
#LANGUAGEDEF = -DSPANISHLANG
#LANGUAGEDEF = -DFRENCHLANG

# STEP 6: CHOOSE ANY OPTIMIZATIONS OR ADD ANY SPECIAL INCLUSIONS
# ------------------------------------------------------------
CFLAGS     = -g -O2 -Wall -Wno-missing-braces -Wno-unused -Wno-deprecated-declarations -Wno-pointer-sign -Wno-dangling-else -Wno-misleading-indentation -I/usr/local/X11/include  -I$(SRC) $(AUDIODEF) $(LANGUAGEDEF)


# STEP 7: ADD ANY SPECIAL LIBRARY PATHS
#         (USEFUL TO POINT TO WHERE THE MESA LIBRARIES RESIDE)
# ------------------------------------------------------------
LIBFLAGS     = 

# you should now be able to type 'make' and everything should be fine ...

#-------------------------------------------------------------------

TARGET 	= battalion

# the sources are all in this directory
SRC	= src
NAMES	= main.o audio.o gprim.o graphics.o objects.o text.o update.o settings.o powers.o effects.o view.o level.o scores.o tanks.o world.o monsters.o keys.o city.o lights.o evolution.o bosses.o objectives.o melee.o traffic.o daily.o savegame.o tutorial.o duo.o growth.o alert.o climate.o army.o base.o swim.o terrain.o second.o worm.o challenge.o input.o clash.o rage.o climb.o defense.o campaign.o weak.o defend.o stats.o tv.o landmarks.o colors.o plant.o editor.o tuning.o roar.o herd.o volcano.o disaster.o arena.o missions.o egg.o missile.o titans.o crane.o mods.o ghost.o capture.o sheet.o mood.o hand.o topple.o slow.o shade.o replay.o split.o dodge.o hurt.o modes.o power.o blaze.o joint.o feel.o film.o photo.o radio.o general.o convoy.o glossary.o funfair.o kraken.o hydrax.o quit.o xclose.o hills.o grip.o parry.o mutation.o signature.o temper.o kongar.o morphax.o slide.o perch.o mountain.o evacuate.o dam.o monuments.o salvo.o metro.o golf.o race.o summit.o trek.o war.o scenario.o pause.o camera.o onehand.o album.o workshop.o wall.o finish.o fusion.o inside.o airport.o tide.o sky.o medusar.o granitor.o floors.o robot.o traps.o squad.o chief.o story.o pages.o gene.o hide.o train.o tourney.o style.o traces.o idle.o recall.o sea.o font.o tgaload.o
OBJ	= $(addprefix $(SRC)/,$(NAMES))

# more objects to link, used by the tests
EXTRAOBJ =

LIBS    = -L/usr/X11R6/lib -lm  

all:	$(TARGET)

#$(OBJ): $(?:.o=.c)
#	$(CC) $(CFLAGS) $(LIBFLAG) $(OS) $(WHICHLIB) $(AUDIOLIB) -c $?

$(TARGET): $(OBJ) $(EXTRAOBJ)
	$(CC) -o $(TARGET) $(OBJ) $(EXTRAOBJ) $(LIBFLAGS) $(GLIB) $(LIBS) $(AUDIODEF) $(AUDIOLIB)

# each object is compiled again when one of its headers or the options change
#-------------------------------------------------------------------

CFLAGS += -MMD -MP

.flags: FORCE
	@echo '$(CC) $(CFLAGS)' | cmp -s - $@ || echo '$(CC) $(CFLAGS)' > $@

$(OBJ) $(EXTRAOBJ): .flags

-include $(OBJ:.o=.d)

clean:
	rm -f $(OBJ) $(OBJ:.o=.d) .flags

# the version for the browser: see INSTALL_WEB.md
#-------------------------------------------------------------------

EMCC	= emcc
GL4ES	= $(HOME)/battalion-web/gl4es
WEBOBJ	= $(NAMES:%.o=web/obj/%.o) web/obj/web.o
WEBFLAGS = -O2 -Wall -Wno-missing-braces -Wno-unused -Wno-deprecated-declarations -Wno-pointer-sign -Wno-dangling-else -Wno-misleading-indentation -Wno-absolute-value -Wno-parentheses-equality -Wno-literal-conversion -Wno-sometimes-uninitialized -DSOUND -Itools/web -I$(SRC) -I$(GL4ES)/include $(LANGUAGEDEF)

web:	web/index.html

web/.flags: FORCE
	@mkdir -p web
	@echo '$(EMCC) $(WEBFLAGS)' | cmp -s - $@ || echo '$(EMCC) $(WEBFLAGS)' > $@

web/obj/%.o: $(SRC)/%.c web/.flags
	@mkdir -p web/obj
	$(EMCC) $(WEBFLAGS) -MMD -MP -c $< -o $@

-include $(WEBOBJ:.o=.d)

WEBMUSIC = $(patsubst battalion.data/%.wav,web/%.mp3,$(wildcard battalion.data/music/*.wav))
WEBPAGE	= tools/web/manifest.webmanifest tools/web/icon-192.png tools/web/icon-512.png
web/index.html: $(WEBOBJ) tools/web.html tools/web.js tools/web/sw.js $(WEBPAGE) $(WEBMUSIC) $(shell find battalion.data -type f)
	$(EMCC) -O2 $(WEBOBJ) $(GL4ES)/lib/libGL.a -sFULL_ES2=1 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1MB -lglut -lopenal \
		-lidbfs.js --pre-js tools/web.js \
		--preload-file battalion.data --exclude-file '*/music/*' \
		--shell-file tools/web.html -o $@
	cp $(WEBPAGE) web/
	sed "s/VERSION/$$(cat web/index.* $(WEBPAGE) $(WEBMUSIC) | cksum | cut -d' ' -f1)/" tools/web/sw.js > web/sw.js

# the page turns them into WAV files again, see tools/web.js
web/music/%.mp3: battalion.data/music/%.wav
	@mkdir -p web/music
	ffmpeg -v error -y -i $< -map_metadata -1 -id3v2_version 0 -b:a 64k $@

webclean:
	rm -rf web website/jeu

# the presentation of the game, with the game in it
site: web
	mkdir -p website/jeu/music
	cp web/index.html web/index.js web/index.wasm web/index.data web/sw.js $(WEBPAGE) website/jeu/
	cp web/music/*.mp3 website/jeu/music/

.PHONY: all clean web site webclean FORCE
FORCE:


