srcdir ?= .
top_srcdir ?= ..
top_builddir ?= $(top_srcdir)

CPPFLAGS += -I$(top_builddir) -I$(top_builddir)/xmms -I$(top_srcdir) -I$(top_srcdir)/libxmms -I$(top_srcdir)/xmms
override CFLAGS += $(shell pkg-config --cflags gtk+-2.0)
LDLIBS += $(shell pkg-config --libs gtk+-2.0)

.PHONY: check clean test-c-lint test-intl-generated-sources test-package-recipes test-plugin-linkage test-release-tools

check: test-xentry test-filebrowser test-font-load test-popup-position test-keyboard-shortcuts test-pluginenum test-outputplugin test-output-pacing test-alsa-pcm-state test-alsa-volume test-mpg123-file-duration test-mpg123-fileinfo test-mpg123-stream-position test-hidpi-scale test-hidpi-startup test-dock-resnap test-playlist-wheel test-app-icon test-charset-repair test-text-filter test-c-lint test-intl-generated-sources test-package-recipes test-plugin-linkage test-release-tools
	./test-xentry
	./test-filebrowser
	./test-font-load
	./test-popup-position
	./test-keyboard-shortcuts
	./test-pluginenum
	./test-outputplugin
	@if [ -f "$(top_builddir)/Output/alsa/.libs/libALSA.so" ]; then \
		./test-output-pacing "$(top_builddir)/Output/alsa/.libs/libALSA.so"; \
	else \
		echo "test-output-pacing: SKIP (ALSA output plugin not built)"; \
	fi
	./test-alsa-pcm-state
	./test-alsa-volume
	./test-mpg123-file-duration
	./test-mpg123-fileinfo
	./test-mpg123-stream-position
	./test-hidpi-scale
	./test-hidpi-startup
	./test-dock-resnap
	./test-playlist-wheel
	./test-app-icon
	./test-charset-repair
	./test-text-filter

test-xentry: $(srcdir)/test-xentry.c $(top_srcdir)/libxmms/xentry.c $(top_srcdir)/libxmms/xentry.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-xentry.c $(top_srcdir)/libxmms/xentry.c $(LDLIBS)

test-filebrowser: override CFLAGS += -ffunction-sections -fdata-sections
test-filebrowser: LDFLAGS += -Wl,--gc-sections
test-filebrowser: $(srcdir)/test-filebrowser.c $(top_srcdir)/xmms/util.c $(top_srcdir)/xmms/util.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-filebrowser.c $(top_srcdir)/xmms/util.c $(LDLIBS) -lX11

test-font-load: override CFLAGS += -ffunction-sections -fdata-sections
test-font-load: LDFLAGS += -Wl,--gc-sections
test-font-load: $(srcdir)/test-font-load.c $(top_srcdir)/xmms/util.c $(top_srcdir)/xmms/util.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-font-load.c $(top_srcdir)/xmms/util.c $(LDLIBS) -lX11

test-hidpi-scale: override CFLAGS += -ffunction-sections -fdata-sections
test-hidpi-scale: LDFLAGS += -Wl,--gc-sections
test-hidpi-scale: $(srcdir)/test-hidpi-scale.c $(top_srcdir)/xmms/util.c $(top_srcdir)/xmms/util.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-hidpi-scale.c $(top_srcdir)/xmms/util.c $(LDLIBS) -lX11

test-hidpi-startup: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-hidpi-startup: $(srcdir)/test-hidpi-startup.c $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-hidpi-startup.c $(LDLIBS) -lX11

test-dock-resnap: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-dock-resnap: $(srcdir)/test-dock-resnap.c $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-dock-resnap.c $(LDLIBS) -lX11 -lXtst

test-playlist-wheel: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-playlist-wheel: $(srcdir)/test-playlist-wheel.c $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-playlist-wheel.c $(LDLIBS) -lX11 -lXtst

test-app-icon: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-app-icon: $(srcdir)/test-app-icon.c $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-app-icon.c $(LDLIBS) -lX11

test-charset-repair: $(srcdir)/test-charset-repair.c $(top_srcdir)/libxmms/charset.c $(top_srcdir)/libxmms/charset.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-charset-repair.c $(top_srcdir)/libxmms/charset.c $(LDLIBS)

test-text-filter: override CFLAGS += -ffunction-sections -fdata-sections
test-text-filter: LDFLAGS += -Wl,--gc-sections
test-text-filter: $(srcdir)/test-text-filter.c $(top_srcdir)/xmms/util.c $(top_srcdir)/xmms/util.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-text-filter.c $(top_srcdir)/xmms/util.c $(LDLIBS) -lX11

test-popup-position: override CFLAGS += -ffunction-sections -fdata-sections
test-popup-position: LDFLAGS += -Wl,--gc-sections
test-popup-position: $(srcdir)/test-popup-position.c $(top_srcdir)/xmms/util.c $(top_srcdir)/xmms/util.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-popup-position.c $(top_srcdir)/xmms/util.c $(LDLIBS) -lX11

test-keyboard-shortcuts: override CFLAGS += -DXMMS_BINARY=\"$(top_builddir)/xmms/xmms\"
test-keyboard-shortcuts: $(srcdir)/test-keyboard-shortcuts.c $(top_builddir)/xmms/xmms
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-keyboard-shortcuts.c $(LDLIBS) -lX11

test-pluginenum: override CFLAGS += -ffunction-sections -fdata-sections -DBUILD_PLUGIN_DIR=\"$(CURDIR)/test-plugins\" -DPLUGIN_DIR=\"/nonexistent\" -DPLUGINSUBS='"Output","Input"'
test-pluginenum: LDFLAGS += -Wl,--gc-sections
test-pluginenum: $(srcdir)/test-pluginenum.c $(top_srcdir)/xmms/pluginenum.c $(top_srcdir)/xmms/pluginenum.h test-plugins/Input/fixture/.libs/libfixture-input.so test-plugins/Output/fixture/.libs/libfixture-output.so
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-pluginenum.c $(top_srcdir)/xmms/pluginenum.c $(LDLIBS) -ldl

test-plugins/Input/fixture/.libs/libfixture-input.so: $(srcdir)/fixture-input-plugin.c
	mkdir -p test-plugins/Input/fixture/.libs
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -shared -o $@ $<

test-plugins/Output/fixture/.libs/libfixture-output.so: $(srcdir)/fixture-output-plugin.c
	mkdir -p test-plugins/Output/fixture/.libs
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -shared -o $@ $<

test-outputplugin: override CFLAGS += -DBUILD_PLUGIN_DIR=\"$(CURDIR)/test-outputplugin-plugins\" -DPLUGIN_DIR=\"/nonexistent\"
test-outputplugin: $(srcdir)/test-outputplugin.c $(top_srcdir)/xmms/outputplugin.c $(top_srcdir)/xmms/outputplugin.h test-outputplugin-plugins/Output/alsa/.libs/libALSA.so
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-outputplugin.c $(top_srcdir)/xmms/outputplugin.c $(LDLIBS)

test-output-pacing: LDFLAGS += -Wl,--export-dynamic -Wl,--no-as-needed -Wl,-rpath,$(top_builddir)/libxmms/.libs
test-output-pacing: $(srcdir)/test-output-pacing.c $(top_srcdir)/xmms/plugin.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-output-pacing.c $(LDLIBS) -L$(top_builddir)/libxmms/.libs -lxmms $(wildcard $(top_builddir)/intl/libintl.a) -ldl

test-outputplugin-plugins/Output/alsa/.libs/libALSA.so:
	mkdir -p test-outputplugin-plugins/Output/alsa/.libs
	touch $@

test-alsa-pcm-state: $(srcdir)/test-alsa-pcm-state.c $(top_srcdir)/Output/alsa/pcm-state.c $(top_srcdir)/Output/alsa/pcm-state.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-alsa-pcm-state.c $(top_srcdir)/Output/alsa/pcm-state.c $(LDLIBS)

test-alsa-volume: override CFLAGS += -ffunction-sections -fdata-sections $(shell pkg-config --cflags alsa)
test-alsa-volume: LDFLAGS += -Wl,--gc-sections
test-alsa-volume: $(srcdir)/test-alsa-volume.c $(top_srcdir)/Output/alsa/audio.c $(top_srcdir)/Output/alsa/alsa.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-alsa-volume.c $(top_srcdir)/Output/alsa/audio.c $(LDLIBS) $(shell pkg-config --libs alsa) -lm -lpthread

test-mpg123-file-duration: override CFLAGS += -ffunction-sections -fdata-sections
test-mpg123-file-duration: LDFLAGS += -Wl,--gc-sections
test-mpg123-file-duration: $(srcdir)/test-mpg123-file-duration.c $(top_srcdir)/Input/mpg123/mpg123.c $(top_srcdir)/Input/mpg123/mpg123.h $(top_srcdir)/Input/mpg123/common.c $(top_srcdir)/Input/mpg123/dxhead.c $(top_srcdir)/Input/mpg123/dxhead.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-mpg123-file-duration.c $(top_srcdir)/Input/mpg123/mpg123.c $(top_srcdir)/Input/mpg123/common.c $(top_srcdir)/Input/mpg123/dxhead.c $(LDLIBS) -lm -lpthread

test-mpg123-fileinfo: override CFLAGS += -ffunction-sections -fdata-sections
test-mpg123-fileinfo: LDFLAGS += -Wl,--gc-sections
test-mpg123-fileinfo: $(srcdir)/test-mpg123-fileinfo.c $(top_srcdir)/Input/mpg123/fileinfo.c $(top_srcdir)/Input/mpg123/id3v2-write.c $(top_srcdir)/Input/mpg123/id3v2-write.h $(top_srcdir)/Input/mpg123/mpg123.c $(top_srcdir)/Input/mpg123/mpg123.h $(top_srcdir)/Input/mpg123/id3.c $(top_srcdir)/Input/mpg123/id3.h $(top_srcdir)/Input/mpg123/id3_frame.c $(top_srcdir)/Input/mpg123/id3_frame_content.c $(top_srcdir)/Input/mpg123/id3_frame_text.c $(top_srcdir)/Input/mpg123/id3_frame_url.c $(top_srcdir)/Input/mpg123/id3_tag.c $(top_srcdir)/Input/mpg123/unicode.c $(top_srcdir)/libxmms/charset.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-mpg123-fileinfo.c $(top_srcdir)/Input/mpg123/id3v2-write.c $(top_srcdir)/Input/mpg123/mpg123.c $(top_srcdir)/Input/mpg123/id3.c $(top_srcdir)/Input/mpg123/id3_frame.c $(top_srcdir)/Input/mpg123/id3_frame_content.c $(top_srcdir)/Input/mpg123/id3_frame_text.c $(top_srcdir)/Input/mpg123/id3_frame_url.c $(top_srcdir)/Input/mpg123/id3_tag.c $(top_srcdir)/Input/mpg123/unicode.c $(top_srcdir)/libxmms/charset.c $(LDLIBS) -lz -lm -lpthread

test-mpg123-stream-position: $(srcdir)/test-mpg123-stream-position.c $(top_srcdir)/Input/mpg123/stream-position.c $(top_srcdir)/Input/mpg123/stream-position.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(srcdir)/test-mpg123-stream-position.c $(top_srcdir)/Input/mpg123/stream-position.c $(LDLIBS)

test-c-lint:
	$(srcdir)/test-c-lint.sh $(top_srcdir)

test-intl-generated-sources:
	$(srcdir)/test-intl-generated-sources.sh $(top_srcdir)

test-package-recipes:
	$(srcdir)/test-package-recipes.sh $(top_srcdir)

test-plugin-linkage:
	$(srcdir)/test-plugin-linkage.sh $(top_builddir)

test-release-tools:
	$(srcdir)/test-release-tools.sh $(top_srcdir)

clean:
	rm -rf test-xentry test-filebrowser test-font-load test-popup-position test-keyboard-shortcuts test-pluginenum test-outputplugin test-output-pacing test-alsa-pcm-state test-alsa-volume test-mpg123-file-duration test-mpg123-fileinfo test-mpg123-stream-position test-hidpi-scale test-hidpi-startup test-dock-resnap test-playlist-wheel test-app-icon test-charset-repair test-text-filter test-plugins test-outputplugin-plugins
