#include "pato_actions.h"
#include <assert.h>
int main(void) {
 assert(pato_display_intent("Mostre Bom dia, turma! na tela."));
 assert(pato_display_intent("Por favor, escreva na tela: Olá!"));
 assert(!pato_display_intent("Não mostre na tela."));
 assert(!pato_display_intent("Pode mostrar?"));
 assert(!pato_display_intent("Escreva na telaria."));
 assert(!pato_display_intent("Vá até a sala e diga bom dia."));
 assert(pato_display_valid("Olá, coração!"));
 assert(!pato_display_valid("  "));
 assert(!pato_display_valid("Linha\nquebrada"));
 assert(!pato_display_valid("Olá 😃"));
 char b[7]={0};
 assert(pato_append_fragment(b,sizeof b,"ab"));
 assert(pato_append_fragment(b,sizeof b,"cd"));
 assert(!pato_append_fragment(b,sizeof b,"xyz"));
 assert(!strcmp(b,"abcd"));
}
