#include <assert.h>
#include <stdint.h>
#include "listen_logic.h"

int main(void) {
    struct listen_state s={0};
    assert(listen_step(&s,1000,true,true)==LISTEN_WAKE && s.active);
    assert(listen_step(&s,1200,false,true)==LISTEN_NONE && !s.speech);
    assert(listen_step(&s,1250,false,true)==LISTEN_SPEECH);
    assert(listen_step(&s,1749,false,false)==LISTEN_NONE && s.active);
    assert(listen_step(&s,1800,false,true)==LISTEN_NONE);
    assert(listen_step(&s,2439,false,false)==LISTEN_NONE && s.active);
    assert(listen_step(&s,2440,false,false)==LISTEN_END_PAUSE && !s.active);

    assert(listen_step(&s,4000,true,false)==LISTEN_WAKE);
    assert(listen_step(&s,8999,false,false)==LISTEN_NONE);
    assert(listen_step(&s,9000,false,false)==LISTEN_END_NO_SPEECH && !s.active);

    assert(listen_step(&s,20000,true,false)==LISTEN_WAKE);
    assert(listen_step(&s,20220,false,true)==LISTEN_SPEECH);
    assert(listen_step(&s,34999,false,true)==LISTEN_NONE);
    assert(listen_step(&s,35000,false,true)==LISTEN_END_LIMIT && !s.active);

    assert(listen_step(&s,UINT32_MAX-300,true,false)==LISTEN_WAKE);
    assert(listen_step(&s,UINT32_MAX-30,false,true)==LISTEN_SPEECH);
    assert(listen_step(&s,608,false,false)==LISTEN_NONE);
    assert(listen_step(&s,609,false,false)==LISTEN_END_PAUSE);
}
