cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(gen1483_variante1)

target_sources(app PRIVATE
  src/main.c
  src/etat.c
  src/materiel.c
  src/acquisition.c
  src/controle.c
  src/securite.c
  src/can_app.c
  src/watchdog.c
  src/supervision.c
  src/journal.c
  src/mesures.c
)

# Code de test : absent de la version nominale
target_sources_ifdef(CONFIG_APP_CHARGE  app PRIVATE src/charge.c)
target_sources_ifdef(CONFIG_APP_TEST_S3 app PRIVATE src/test_s3.c)
