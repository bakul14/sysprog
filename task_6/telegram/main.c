#include "chat.h"
#include "options.h"

#include <stdio.h>
#include <sysexits.h>

int main(const int argc, char *argv[])
{
  ChatConfig_t config = {};

  const bool options_ok = options_parse(argc, argv, &config);

  const int ret = options_ok ? terminal_chat_run(&config) : EX_USAGE;

  if (EX_USAGE == ret) {
    fputs(k_tg_help_message, stderr);
  }

  return ret;
}
