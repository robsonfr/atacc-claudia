-- Script do MAME para os testes (ver joga.sh): roteiro de botoes e robo
-- que joga entre os quadros BOT_INI e BOT_FIM
local nomes = {["1"]="P1 Button 1", ["2"]="P1 Button 2", U="P1 Up", D="P1 Down", L="P1 Left", R="P1 Right"}
local porta = manager.machine.ioport.ports[":ctrl1:mspad:JOYPAD"]
local pausa = manager.machine.ioport.ports[":PAUSE"]
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local A = {}
for k, v in string.gmatch(os.getenv("ENDS"), "([%w_]+)=(%x+)") do A[k] = tonumber(v, 16) end
local function s16(a) local v = mem:read_u16(a) if v >= 0x8000 then v = v - 0x10000 end return v end
local function u32(a) return mem:read_u32(a) end
local ev, fim = {}, 0
for t, a in string.gmatch(os.getenv("ROTEIRO"), "(%d+):(%S+)") do
  t = tonumber(t); ev[t] = ev[t] or {}; table.insert(ev[t], a); if t > fim then fim = t end
end
local bot_ini = tonumber(os.getenv("BOT_INI") or "0")
local bot_fim = tonumber(os.getenv("BOT_FIM") or "0")
local mira = tonumber(os.getenv("MIRA") or "0")      -- deslocamento da mira (para errar de proposito)
local f = 0
local ant = ""
local function set(k, v) porta.fields[nomes[k]]:set_value(v) end
emu.register_frame_done(function()
  f = f + 1
  for _, a in ipairs(ev[f] or {}) do
    local c, k = a:sub(1,1), a:sub(2)
    if c == "d" or c == "u" then
      local v = (c == "d") and 1 or 0
      if k == "P" then for _, fld in pairs(pausa.fields) do fld:set_value(v) end else set(k, v) end
    elseif a == "snap" then manager.machine.video:snapshot()
    elseif c == "w" then
      local ad, v = k:match("([%w_]+)=(%x+)")
      local addr = A[ad] or tonumber(ad, 16)
      mem:write_u8(addr, tonumber(v, 16))
    elseif c == "W" then   -- W<nome>=<valor decimal 32 bits>
      local ad, v = k:match("([%w_]+)=(%d+)")
      mem:write_u32(A[ad], tonumber(v))
    end
  end
  if f >= bot_ini and f < bot_fim then
    local sx, ex, ey = s16(A.ship_x), s16(A.enemy_x), s16(A.enemy_y)
    local alvo = ex + mira
    if os.getenv("TELE") and ey >= 10 and ey < 128 then mem:write_u16(A.ship_x, alvo & 0xFFFF); sx = alvo end
    set("L", 0); set("R", 0); set("1", 0)
    if sx < alvo - 1 then set("R", 1) elseif sx > alvo + 1 then set("L", 1)
    elseif ey >= 10 and ey < 120 and not os.getenv("NOFIRE") then set("1", 1) end
  elseif f == bot_fim then set("L", 0); set("R", 0); set("1", 0)
  end
  if os.getenv("NOME") and f % 20 == 0 then print("nome", f, string.char(mem:read_u8(A.r_name), mem:read_u8(A.r_name+1), mem:read_u8(A.r_name+2))) end
  local st = string.format("score=%d lives=%d count=%d record=%d", u32(A.score), mem:read_u8(A.lives), mem:read_u8(A.enemy_count), u32(A.record))
  if st ~= ant then print(string.format("Q%d %s", f, st)); ant = st end
  if f >= fim then manager.machine:exit() end
end)
