#ifndef _SERVER_H
#define _SERVER_H

extern const char *authpass;

void server_clev(int ep, int map);
void server_intermissionthink(void);
void server_finishround(void);
void server_pickmap(void);
void server_newround(void);
void server_filldummygs(void);

#endif