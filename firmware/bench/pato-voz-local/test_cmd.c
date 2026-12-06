#include "pato_ab.h"
#include <assert.h>
int main(void){
 assert(pato_test_mode("Usar voz local.")==PATO_SET_VOICE_LOCAL);
 assert(pato_test_mode("USAR A VOZ LOCAL!") == PATO_SET_VOICE_LOCAL);
 assert(pato_test_mode("Usar voz online.")==PATO_SET_VOICE_AUTO);
 assert(pato_test_mode("Usar a voz online.")==PATO_SET_VOICE_AUTO);
 assert(pato_test_mode("Qual a diferenca entre usar voz local e online?")==0);
 assert(pato_test_mode("Teste cinco.")==7);
 assert(pato_test_mode("Teste quatro.")==6);
 assert(pato_test_mode("Voz Fish.")==6);
 assert(pato_test_mode("Voz Gemini.")==5);
 assert(pato_test_mode("Voz online.")==4);
 assert(pato_test_mode("Voz local.")==3);
 assert(pato_test_mode("Teste de voz.")==1);
 assert(pato_test_mode("qual a sua cor favorita?")==0);
}
