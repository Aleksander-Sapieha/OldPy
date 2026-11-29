# Note: make install and make uninstall require sudo

all:
	@cd src && make && cd ..

install: all
	@mkdir -p /usr/local/lib/ogpy
	@install -m 755 src/ogpy /usr/local/bin
	@install lib/*.ogpy /usr/local/lib/ogpy

uninstall:
	@rm /usr/local/bin/ogpy

clean:
	@cd src && make clean