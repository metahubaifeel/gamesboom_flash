/* Grouped gamepad navigation. Action IDs and their handlers stay unchanged.
 * No SDL dependency: the focus graph is tested on the host. */
#ifndef GAMESBOOM_CONSOLE_NAVIGATION_H
#define GAMESBOOM_CONSOLE_NAVIGATION_H
#define HOME_ROWS 12
enum { HOME_BIND=0, HOME_STICK=1, HOME_POINTER=2, HOME_BRIGHT=3, HOME_VOLUME=4, HOME_BACKUP=5, HOME_RESTORE=6, HOME_LANG=7, HOME_SAVE=8, HOME_RESUME=9, HOME_EXIT=10, HOME_FF=11 };
static const int console_actions[3][4]={
    {HOME_RESUME,HOME_BACKUP,HOME_RESTORE,HOME_EXIT},
    {HOME_BIND,HOME_POINTER,HOME_STICK,HOME_SAVE},
    {HOME_BRIGHT,HOME_VOLUME,HOME_LANG,HOME_FF}
};
static int console_group(int action){
    for(int g=0;g<3;g++)for(int i=0;i<4;i++)
        if(console_actions[g][i]==action && action>=0)return g;
    return 0;
}
static int console_count(int group){(void)group;return 4;}
static int console_index(int action){
    int g=console_group(action);
    for(int i=0;i<console_count(g);i++)if(console_actions[g][i]==action)return i;
    return 0;
}
static int console_move(int action,int delta){
    int g=console_group(action),n=console_count(g);
    return console_actions[g][(console_index(action)+delta%n+n)%n];
}
/* Remember the last focus in each group, not a single global list offset. */
static int console_tab(int action,int delta,int remembered[3]){
    int group=console_group(action);
    remembered[group]=console_index(action);
    group=(group+delta%3+3)%3;
    int i=remembered[group];if(i<0 || i>=console_count(group))i=0;
    return console_actions[group][i];
}
#endif
