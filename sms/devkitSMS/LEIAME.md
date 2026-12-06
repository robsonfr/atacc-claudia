# devkitSMS (cópia parcial)

Arquivos do [devkitSMS](https://github.com/sverx/devkitSMS), de sverx, copiados do commit
`88247a73c4f368b52786b92deede43dd75bd736e` (5 dez. 2026), para que o port compile sem baixar nada:

| Arquivo | Origem | Licença |
|---|---|---|
| `SMSlib.h`, `SMSlib.lib`, `peep-rules.txt` | `SMSlib/` | domínio público (`LICENSE-SMSlib`) |
| `crt0_sms.rel`, `crt0_sms.s` | `crt0/` | GPL 2 com exceção para o programa ligado (`COPYING-crt0.txt` e o cabeçalho de `crt0_sms.s`) |
| `makesms.c` | `tools/makesms/src/` | domínio público (`LICENSE-makesms`) |

`LICENSES.txt` é o resumo das licenças do devkitSMS. O `Makefile` do port compila o `makesms` com o `cc` do sistema.
