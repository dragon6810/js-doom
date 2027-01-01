#include "config.h"

#include <emscripten.h>
#include <stdio.h>
#include <string.h>

#include "command.h"
#include "input.h"

#define CONFIG_MAXLEN 8192

EM_JS_DEPS(config, "$UTF8ToString,$stringToUTF8");

EM_JS(void, js_configsave, (const char* str), {
    try { localStorage.setItem("config", UTF8ToString(str)); } catch(e) {}
});

EM_JS(int, js_configload, (char* buf, int size), {
    try {
        var str = localStorage.getItem("config");
        if(str === null) return 0;
        stringToUTF8(str, buf, size);
        return 1;
    } catch(e) { return 0; }
});

static char saved[CONFIG_MAXLEN] = {};
static float lastcheck = 0;

static void config_build(char* buf, int size)
{
    int i, len;

    buf[0] = len = 0;
    for(i=0; i<command_ncvar && len<size; i++)
        if(cvars[i].save)
            len += snprintf(buf + len, size - len, "%s %g\n", cvars[i].name, *cvars[i].value);

    if(len < size)
        input_writebinds(buf + len, size - len);
}

void config_load(void)
{
    char *line;
    char buf[CONFIG_MAXLEN];

    if(js_configload(buf, sizeof(buf)))
    {
        input_unbindall();
        for(line=strtok(buf, "\n"); line; line=strtok(NULL, "\n"))
            command_parse(line, 0);
    }

    config_build(saved, sizeof(saved));
}

void config_tick(float time)
{
    char buf[CONFIG_MAXLEN];

    if(time - lastcheck < 1)
        return;
    lastcheck = time;

    config_build(buf, sizeof(buf));
    if(!strcmp(buf, saved))
        return;

    strcpy(saved, buf);
    js_configsave(buf);
}