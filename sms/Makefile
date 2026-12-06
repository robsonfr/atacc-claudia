# ATAC-C para Master System: make (precisa de sdcc 4.2+, python3 e cc)

DK      = devkitSMS
B       = build
SDCC    = sdcc
CFLAGS  = -mz80 --peep-file $(DK)/peep-rules.txt -I$(DK) -I$(B)
BANCOS  = 2 3 4

all: atacc.sms

$(B)/makesms: $(DK)/makesms.c
	@mkdir -p $(B)
	cc -O2 -o $@ $<

$(B)/dados.h $(B)/dados.c $(foreach n,$(BANCOS),$(B)/banco$(n).c): gera_dados.py ferramentas/bgi.py
	python3 gera_dados.py $(B)

$(B)/atacc.rel: atacc.c $(B)/dados.h
	$(SDCC) -c $(CFLAGS) -o $@ $<

$(B)/dados.rel: $(B)/dados.c
	$(SDCC) -c $(CFLAGS) -o $@ $<

$(B)/banco%.rel: $(B)/banco%.c
	$(SDCC) -c $(CFLAGS) --constseg BANK$* -o $@ $<

$(B)/atacc.ihx: $(B)/atacc.rel $(B)/dados.rel $(foreach n,$(BANCOS),$(B)/banco$(n).rel)
	$(SDCC) -o $@ -mz80 --no-std-crt0 --data-loc 0xC000 \
	  $(foreach n,$(BANCOS),-Wl-b_BANK$(n)=0x$(n)8000) \
	  $(DK)/crt0_sms.rel $(B)/atacc.rel $(B)/dados.rel $(DK)/SMSlib.lib \
	  $(foreach n,$(BANCOS),$(B)/banco$(n).rel)

atacc.sms: $(B)/atacc.ihx $(B)/makesms
	$(B)/makesms $< $@
	@ls -l $@

clean:
	rm -rf $(B) atacc.sms

.PHONY: all clean
