# Note: make install and make uninstall require sudo

install:
	@cd src && make && cd ..
	@install -m 755 src/ogpy /usr/local/bin

uninstall:
	@rm /usr/local/bin/ogpy

clean:
	@cd src && make clean