PYTHON?=python3.12
FONT?=/usr/local/share/fonts/cantarell/Cantarell-VF.otf
all: bootflow
atlas.h: atlas.py
	${PYTHON} atlas.py ${FONT} > atlas.h.tmp && mv atlas.h.tmp atlas.h
bootflow: bootflow.c atlas.h
	${CC} -O2 -Wall -Wextra -Werror -o bootflow bootflow.c
test: bootflow
	sh test.sh
preview: bootflow
	sh preview.sh
