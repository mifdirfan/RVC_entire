/*
 * main.c
 *
 * C entry point of the RVC controller program. Delegates to the Main module
 * (rvc_main.c): sensor arrivals on stdin, delivered commands on stdout.
 */
#include <stdio.h>

#include "rvc_main.h"

int main(void)
{
    return RvcMain_Run(stdin, stdout);
}
