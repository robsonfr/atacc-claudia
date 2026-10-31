# ATAC-C para Android - requer JDK (8 a 21), Python 3 e acesso ao Maven Central.
# Nao usa o SDK do Android: compila com o android.jar da API 16 (Maven Central),
# gera o DEX com o dx e monta o APK com empacota.py.

FERR    = ferramentas
ANDJAR  = $(FERR)/android-4.1.1.4.jar
DXJAR   = $(FERR)/dalvik-dx-16.0.1.jar
MAVEN   = https://repo.maven.apache.org/maven2
FONTES  = $(wildcard src/br/etelg/atacc/*.java)
CHAVE   = atacc-teste.keystore
SENHA   = atacc1994

all: atacc.apk

$(ANDJAR):
	mkdir -p $(FERR)
	curl -fsSL -o $@ $(MAVEN)/com/google/android/android/4.1.1.4/android-4.1.1.4.jar
	echo "3fb039385e71e9aa2ba547ea9ea8caa34a4ffac7  $@" | sha1sum -c -

$(DXJAR):
	mkdir -p $(FERR)
	curl -fsSL -o $@ $(MAVEN)/com/jakewharton/android/repackaged/dalvik-dx/16.0.1/dalvik-dx-16.0.1.jar
	echo "71ac16d1f34143d86440fca923422f9c2e2ac403  $@" | sha1sum -c -

build/classes.dex: $(FONTES) $(ANDJAR) $(DXJAR)
	rm -rf build/classes && mkdir -p build/classes
	javac -nowarn --release 8 -cp $(ANDJAR) -d build/classes $(FONTES)
	java -cp $(DXJAR) com.android.dx.command.Main --dex --min-sdk-version=18 --output=$@ build/classes

$(CHAVE):
	keytool -genkeypair -keystore $@ -storepass $(SENHA) -keypass $(SENHA) -alias atacc \
		-keyalg RSA -keysize 2048 -validity 20000 -dname "CN=ATAC-C, O=ETE Lauro Gomes, C=BR"

atacc.apk: build/classes.dex empacota.py $(CHAVE)
	python3 empacota.py base build/classes.dex ../original build/base.apk
	jarsigner -keystore $(CHAVE) -storepass $(SENHA) -sigalg SHA256withRSA -digestalg SHA-256 \
		-signedjar build/assinado.apk build/base.apk atacc
	python3 empacota.py alinha build/assinado.apk $@
	jarsigner -verify $@ | tail -1

# testa o jogo no PC (sem Android), gerando capturas em PNG
teste: build/teste/ok
build/teste/ok: $(FONTES) testes/br/etelg/atacc/TesteDesktop.java testes/roteiro.txt
	rm -rf build/teste-classes && mkdir -p build/teste-classes build/teste
	javac -d build/teste-classes src/br/etelg/atacc/Bgi.java src/br/etelg/atacc/FonteChr.java \
		src/br/etelg/atacc/Pc.java src/br/etelg/atacc/Jogo.java testes/br/etelg/atacc/TesteDesktop.java
	java -cp build/teste-classes br.etelg.atacc.TesteDesktop ../original testes/roteiro.txt build/teste
	touch $@

clean:
	rm -rf build atacc.apk

.PHONY: all teste clean
