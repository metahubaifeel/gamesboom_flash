#include <assert.h>
#include <stdio.h>
#include "console-navigation.h"
int main(void){
    unsigned seen=0;
    for(int g=0;g<3;g++){
        int n=console_count(g);
        for(int i=0;i<n;i++){
            int action=console_actions[g][i];
            assert(action>=0 && action<HOME_ROWS);
            assert(!(seen&(1u<<action)));seen|=1u<<action;
            assert(console_group(action)==g && console_index(action)==i);
            assert(console_move(console_move(action,1),-1)==action);
            assert(console_move(action,n)==action);
            assert(console_move(action,-n)==action);
            assert(console_move(action,1)==console_actions[g][(i+1)%n]);
            int memory[3]={0};int next=console_tab(action,1,memory);
            assert(console_group(next)==(g+1)%3);
            assert(console_tab(next,-1,memory)==action);
        }
    }
    assert(seen==(1u<<HOME_ROWS)-1);
    /* Returning from the editor to Save must reveal the controls group. */
    assert(console_group(HOME_SAVE)==console_group(HOME_BIND));
    assert(console_move(HOME_RESUME,-1)==HOME_EXIT);
    assert(console_group(HOME_FF)==2 && console_move(HOME_LANG,1)==HOME_FF);
    assert(console_move(HOME_FF,1)==HOME_BRIGHT && console_move(HOME_FF,-1)==HOME_LANG);
    int memory[3]={0};
    int row=console_tab(HOME_RESTORE,1,memory);assert(row==HOME_BIND);
    row=console_tab(HOME_STICK,1,memory);assert(row==HOME_BRIGHT);
    row=console_tab(HOME_LANG,1,memory);assert(row==HOME_RESTORE);
    row=console_tab(row,1,memory);assert(row==HOME_STICK);
    row=console_tab(row,1,memory);assert(row==HOME_LANG);
    puts("PASS: all 12 actions reachable; grouped wrap, inverse and remembered focus");
}
