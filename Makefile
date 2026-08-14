.PHONY: all clean suite unlocker

all: suite unlocker

suite:
	$(MAKE) -C phison_suite

unlocker:
	$(MAKE) -C unlocker

clean:
	$(MAKE) -C phison_suite clean
	$(MAKE) -C unlocker clean
