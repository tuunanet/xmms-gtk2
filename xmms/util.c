/*  XMMS - Cross-platform multimedia player
 *  Copyright (C) 1998-2001  Peter Alm, Mikael Alm, Olle Hallnas,
 *                           Thomas Nilsson and 4Front Technologies
 *  Copyright (C) 1999-2006  Haavard Kvaalen <havardk@xmms.org>
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */
#include "xmms.h"
#include <gdk/gdkprivate.h>
#include <X11/Xlib.h>
#include <X11/Xresource.h>
#include <sys/ipc.h>
#include <ctype.h>
#ifdef HAVE_FTS_H
#include <fts.h>
#endif

static GQuark quark_popup_data;


/*
 * find_file_recursively() by J�rg Schuler Wed, 17 Feb 1999 23:50:52
 * +0100 Placed under GPL version 2 or (at your option) any later
 * version
 */
/*
 * find <file> in directory <dirname> or subdirectories.  return
 * pointer to complete filename which has to be freed by calling
 * "g_free()" after use. Returns NULL if file could not be found.
 */
gchar *find_file_recursively(const char *dirname, const char *file)
{
	DIR *dir;
	struct dirent *dirent;
	char *result, *found;
	struct stat buf;

	if ((dir = opendir(dirname)) == NULL)
		return NULL;

	while ((dirent = readdir(dir)) != NULL)
	{
		/* Don't scan "." and ".." */
		if (!strcmp(dirent->d_name, ".") ||
		    !strcmp(dirent->d_name, ".."))
			continue;
		/* We need this in order to find out if file is directory */
		found = g_strconcat(dirname, "/", dirent->d_name, NULL);
		if (stat(found, &buf) != 0)
		{
			/* Error occured */
			g_free(found);
			closedir(dir);
			return NULL;
		}
		if (!S_ISDIR(buf.st_mode))
		{
			/* Normal file -- maybe just what we are looking for? */
			if (!strcasecmp(dirent->d_name, file))
			{
				if (strlen(found) > FILENAME_MAX)
				{
					/* No good! File + path too long */
					g_free(found);
					closedir(dir);
					return NULL;
				}
				else
				{
					closedir(dir);
					return found;
				}
			}
		}
		g_free(found);
	}
	rewinddir(dir);
	while ((dirent = readdir(dir)) != NULL)
	{
		/* Don't scan "." and ".." */
		if (!strcmp(dirent->d_name, ".") ||
		    !strcmp(dirent->d_name, ".."))
			continue;
		/* We need this in order to find out if file is directory */
		found = g_strconcat(dirname, "/", dirent->d_name, NULL);
		if (stat(found, &buf) != 0)
		{
			/* Error occured */
			g_free(found);
			closedir(dir);
			return NULL;
		}
		if (S_ISDIR(buf.st_mode))
		{
			/* Found directory -- descend into it */
			result = find_file_recursively(found, file);
			if (result != NULL)
			{	/* Found file there -- exit */
				g_free(found);
				closedir(dir);
				return result;
			}
		}
		g_free(found);
	}
	closedir(dir);
	return NULL;
}

void del_directory(const char *dirname)
{
#ifdef HAVE_FTS_H
	char * const argv[2] = { (char *) dirname, NULL };
	FTS *fts;
	FTSENT *p;

	fts = fts_open(argv, FTS_PHYSICAL, NULL);
	while ((p = fts_read(fts)) != NULL) {
		switch (p->fts_info) {
		case FTS_D:
			break;
		case FTS_DNR:
		case FTS_ERR:
			break;
		case FTS_DP:
			rmdir(p->fts_accpath);
			break;
		default:
			unlink(p->fts_accpath);
			break;
		}
	}
	fts_close(fts);
#else /* !HAVE_FTS_H */
	DIR *dir;
	struct dirent *dirent;
	char *file;

	if ((dir = opendir(dirname)) != NULL)
	{
		while ((dirent = readdir(dir)) != NULL)
		{
			if (strcmp(dirent->d_name, ".") && strcmp(dirent->d_name, ".."))
			{
				file = g_strdup_printf("%s/%s", dirname, dirent->d_name);
				if (unlink(file) == -1)
					if (errno == EISDIR)
						del_directory(file);
				g_free(file);
			}
		}
		closedir(dir);
	}
	rmdir(dirname);
#endif /* !HAVE_FTS_H */
}

GdkImage *create_scaled_image(GdkImage * img, gint scale)
{
	GdkImage *scaledimg;
	register guint x, y, rx, ry;

	/*
	 * Pixel-replication scaler: each source pixel becomes an
	 * scale x scale block of identical pixels. Integer scale only,
	 * so skin pixel art stays crisp.
	 */

	scaledimg = gdk_image_new(GDK_IMAGE_NORMAL, gdk_visual_get_best_with_depth(img->depth), img->width * scale, img->height * scale);
	if (scaledimg->bpp == 1)
	{
		char *srcptr, *ptr;

		srcptr = GDK_IMAGE_XIMAGE(img)->data;
		ptr = GDK_IMAGE_XIMAGE(scaledimg)->data;

		for (y = 0; y < img->height; y++)
		{
			for (ry = 0; ry < (guint) scale; ry++)
			{
				char *row = ptr;
				for (x = 0; x < img->width; x++)
				{
					gint8 pix = *srcptr++;
					for (rx = 0; rx < (guint) scale; rx++)
						*row++ = pix;
				}
				srcptr -= img->width;
				ptr = row + scaledimg->bpl - scaledimg->width;
			}
			srcptr += img->bpl;
		}
	}
	if (scaledimg->bpp == 2)
	{
		guint16 *srcptr, *ptr;

		srcptr = (guint16 *) GDK_IMAGE_XIMAGE(img)->data;
		ptr = (guint16 *) GDK_IMAGE_XIMAGE(scaledimg)->data;

		for (y = 0; y < img->height; y++)
		{
			for (ry = 0; ry < (guint) scale; ry++)
			{
				guint16 *row = ptr;
				for (x = 0; x < img->width; x++)
				{
					guint16 pix = *srcptr++;
					for (rx = 0; rx < (guint) scale; rx++)
						*row++ = pix;
				}
				srcptr -= img->width;
				ptr = row + scaledimg->bpl / 2 - scaledimg->width;
			}
			srcptr += img->bpl / 2;
		}
	}
	if (scaledimg->bpp == 3)
	{
		char *srcptr, *ptr;

		srcptr = GDK_IMAGE_XIMAGE(img)->data;
		ptr = GDK_IMAGE_XIMAGE(scaledimg)->data;

		for (y = 0; y < img->height; y++)
		{
			for (ry = 0; ry < (guint) scale; ry++)
			{
				char *row = ptr;
				for (x = 0; x < img->width; x++)
				{
					char pix1 = *srcptr++;
					char pix2 = *srcptr++;
					char pix3 = *srcptr++;
					for (rx = 0; rx < (guint) scale; rx++)
					{
						*row++ = pix1;
						*row++ = pix2;
						*row++ = pix3;
					}
				}
				srcptr -= img->width * 3;
				ptr = row + scaledimg->bpl - scaledimg->width * 3;
			}
			srcptr += img->bpl;
		}
	}
	if (scaledimg->bpp == 4)
	{
		register guint32 *srcptr, *ptr, pix;

		srcptr = (guint32 *) GDK_IMAGE_XIMAGE(img)->data;
		ptr = (guint32 *) GDK_IMAGE_XIMAGE(scaledimg)->data;

		for (y = 0; y < img->height; y++)
		{
			for (ry = 0; ry < (guint) scale; ry++)
			{
				guint32 *row = ptr;
				for (x = 0; x < img->width; x++)
				{
					pix = *srcptr++;
					for (rx = 0; rx < (guint) scale; rx++)
						*row++ = pix;
				}
				srcptr -= img->width;
				ptr = row + scaledimg->bpl / 4 - scaledimg->width;
			}
			srcptr += img->bpl / 4;
		}
	}
	return scaledimg;
}

/* Expands a width x height indexed-color frame (one byte per pixel)
 * by an integer scale factor through pixel replication; dest must be
 * width * scale x height * scale bytes. */
void util_expand_indexed_frame(const guchar *frame, gint width, gint height,
			       guchar *dest, gint scale)
{
	gint x, y, rx, ry;
	gint dest_width = width * scale;

	for (y = 0; y < height; y++)
	{
		for (ry = 0; ry < scale; ry++)
		{
			guchar *row = dest + (y * scale + ry) * dest_width;

			for (x = 0; x < width; x++)
			{
				guchar pix = frame[y * width + x];

				for (rx = 0; rx < scale; rx++)
					row[x * scale + rx] = pix;
			}
		}
	}
}

static char *read_string(const char *filename, const char *section, const char *key, gboolean comment)
{
	FILE *file;
	char *buffer, *ret_buffer = NULL;
	int found_section = 0, off = 0, len = 0;
	struct stat statbuf;

	if (!filename)
		return NULL;

	if ((file = fopen(filename, "r")) == NULL)
		return NULL;

	if (stat(filename, &statbuf) < 0)
	{
		fclose(file);
		return NULL;
	}

	buffer = g_malloc(statbuf.st_size);
	fread(buffer, 1, statbuf.st_size, file);
	while (!ret_buffer && off < statbuf.st_size)
	{
		while (off < statbuf.st_size &&
		       (buffer[off] == '\r' || buffer[off] == '\n' ||
			buffer[off] == ' ' || buffer[off] == '\t'))
			off++;
		if (off >= statbuf.st_size)
			break;
		if (buffer[off] == '[')
		{
			int slen = strlen(section);
			off++;
			found_section = 0;
			if (off + slen + 1 < statbuf.st_size &&
			    !strncasecmp(section, &buffer[off], slen))
			{
				off += slen;
				if (buffer[off] == ']')
				{
					off++;
					found_section = 1;
				}
			}
		}
		else if (found_section && off + strlen(key) < statbuf.st_size &&
			 !strncasecmp(key, &buffer[off], strlen(key)))
		{
			off += strlen(key);
			while (off < statbuf.st_size &&
			       (buffer[off] == ' ' || buffer[off] == '\t'))
				off++;
			if (off >= statbuf.st_size)
				break;
			if (buffer[off] == '=')
			{
				off++;
				while (off < statbuf.st_size &&
				       (buffer[off] == ' ' ||
					buffer[off] == '\t'))
					off++;
				if (off >= statbuf.st_size)
					break;
				len = 0;
				while (off + len < statbuf.st_size &&
				       buffer[off + len] != '\r' &&
				       buffer[off + len] != '\n' &&
				       (!comment ||
					buffer[off + len] != ';'))
					len++;
				ret_buffer = g_strndup(&buffer[off], len);
				off += len;
			}
		}
		while (off < statbuf.st_size &&
		       buffer[off] != '\r' && buffer[off] != '\n')
			off++;
	}

	g_free(buffer);
	fclose(file);
	return ret_buffer;
}

char *read_ini_string(const char *filename, const char *section, const char *key)
{
	return read_string(filename, section, key, TRUE);
}

char *read_ini_string_no_comment(const char *filename, const char *section, const char *key)
{
	return read_string(filename, section, key, FALSE);
}

GArray *string_to_garray(const gchar * str)
{
	GArray *array;
	gint temp;
	const gchar *ptr = str;
	gchar *endptr;

	array = g_array_new(FALSE, TRUE, sizeof (gint));
	for (;;)
	{
		temp = strtol(ptr, &endptr, 10);
		if (ptr == endptr)
			break;
		g_array_append_val(array, temp);
		ptr = endptr;
		while (!isdigit(*ptr) && (*ptr) != '\0')
			ptr++;
		if (*ptr == '\0')
			break;
	}
	return (array);
}

GArray *read_ini_array(const gchar * filename, const gchar * section, const gchar * key)
{
	gchar *temp;
	GArray *a;

	if ((temp = read_ini_string(filename, section, key)) == NULL)
		return NULL;
	a = string_to_garray(temp);
	g_free(temp);
	return a;
}

void glist_movedown(GList * list)
{
	gpointer temp;

	if (g_list_next(list))
	{
		temp = list->data;
		list->data = list->next->data;
		list->next->data = temp;
	}
}

void glist_moveup(GList * list)
{
	gpointer temp;

	if (g_list_previous(list))
	{
		temp = list->data;
		list->data = list->prev->data;
		list->prev->data = temp;
	}
}

struct MenuPos
{
	gint x;
	gint y;
};

void util_move_popup_window(GtkWidget *window, gint x, gint y)
{
	/* Preserve the requested initial position when GTK maps the popup. */
	gtk_window_move(GTK_WINDOW(window), x, y);
}

static void util_menu_position(GtkMenu *menu, gint *x, gint *y,
			       gboolean *push_in, gpointer data)
{
	GtkRequisition requisition;
	gint screen_width;
	gint screen_height;
	struct MenuPos *pos = data;

	gtk_widget_size_request(GTK_WIDGET(menu), &requisition);

	screen_width = gdk_screen_width();
	screen_height = gdk_screen_height();

	*x = CLAMP(pos->x - 2, 0, MAX(0, screen_width - requisition.width));
	*y = CLAMP(pos->y - 2, 0, MAX(0, screen_height - requisition.height));
	*push_in = FALSE;
}

static void util_menu_delete_popup_data(GtkObject *object,
					GtkItemFactory *ifactory)
{
	gtk_signal_disconnect_by_func(object,
				      GTK_SIGNAL_FUNC(util_menu_delete_popup_data),
				      ifactory);
	gtk_object_remove_data_by_id(GTK_OBJECT(ifactory), quark_popup_data);
}


/*
 * util_item_factory_popup[_with_data]() is a replacement for
 * gtk_item_factory_popup[_with_data]().
 *
 * The difference is that the menu is always popped up whithin the
 * screen.  This means it does not neccesarily pop up at (x,y).
 */

void util_item_factory_popup_with_data(GtkItemFactory * ifactory,
				       gpointer data, GtkDestroyNotify destroy,
				       guint x, guint y,
				       guint mouse_button, guint32 time)
{
	static GQuark quark_user_menu_pos = 0;
	struct MenuPos *pos;

	if (!quark_user_menu_pos)
		quark_user_menu_pos =
			g_quark_from_static_string("user_menu_pos");

	if (!quark_popup_data)
		quark_popup_data =
			g_quark_from_static_string("GtkItemFactory-popup-data");

	pos = gtk_object_get_data_by_id(GTK_OBJECT(ifactory),
					quark_user_menu_pos);
	if (!pos)
	{
		pos = g_malloc0(sizeof (struct MenuPos));

		gtk_object_set_data_by_id_full(GTK_OBJECT(ifactory->widget),
					       quark_user_menu_pos, pos, g_free);
	}
	pos->x = x;
	pos->y = y;

	if (data != NULL)
	{
		gtk_object_set_data_by_id_full(GTK_OBJECT (ifactory),
					       quark_popup_data,
					       data, destroy);
		gtk_signal_connect(GTK_OBJECT(ifactory->widget),
				   "selection-done",
				   GTK_SIGNAL_FUNC(util_menu_delete_popup_data),
				   ifactory);
	}

	gtk_menu_popup(GTK_MENU(ifactory->widget), NULL, NULL,
		       util_menu_position, pos, mouse_button, time);
}

void util_item_factory_popup(GtkItemFactory * ifactory, guint x, guint y,
			     guint mouse_button, guint32 time)
{
	util_item_factory_popup_with_data(ifactory, NULL, NULL, x, y,
					  mouse_button, time);
}

static gint util_find_compare_func(gconstpointer a, gconstpointer b)
{
	return strcasecmp(a, b);
}

static void util_add_url_callback(GtkWidget *w, GtkWidget *entry)
{
	gchar *text;
	GList *node;

	text = gtk_entry_get_text(GTK_ENTRY(entry));
	if(!g_list_find_custom(cfg.url_history, text, util_find_compare_func))
	{
		cfg.url_history = g_list_prepend(cfg.url_history, g_strdup(text));
		while (g_list_length(cfg.url_history) > 30)
		{
			node = g_list_last(cfg.url_history);
			g_free(node->data);
			cfg.url_history = g_list_remove_link(cfg.url_history, node);
		}
	}
}

GtkWidget* util_create_add_url_window(gchar *caption, GtkSignalFunc ok_func, GtkSignalFunc enqueue_func)
{
	GtkWidget *win, *vbox, *bbox, *ok, *enqueue, *cancel, *combo;

	win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
	gtk_window_set_title(GTK_WINDOW(win), caption);
	gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_MOUSE);
	gtk_window_set_default_size(GTK_WINDOW(win), 400, -1);
	gtk_container_set_border_width(GTK_CONTAINER(win), 10);

	vbox = gtk_vbox_new(FALSE, 10);
	gtk_container_add(GTK_CONTAINER(win), vbox);

	combo = gtk_combo_new();
	if(cfg.url_history)
		gtk_combo_set_popdown_strings(GTK_COMBO(combo), cfg.url_history);
	gtk_signal_connect(GTK_OBJECT(GTK_COMBO(combo)->entry), "activate", GTK_SIGNAL_FUNC(util_add_url_callback), GTK_COMBO(combo)->entry);
	gtk_signal_connect(GTK_OBJECT(GTK_COMBO(combo)->entry), "activate", ok_func, GTK_COMBO(combo)->entry);
	gtk_box_pack_start(GTK_BOX(vbox), combo, FALSE, FALSE, 0);
	gtk_window_set_focus(GTK_WINDOW(win), GTK_COMBO(combo)->entry);
	gtk_entry_set_text(GTK_ENTRY(GTK_COMBO(combo)->entry), "");
	gtk_combo_set_use_arrows_always(GTK_COMBO(combo), TRUE);
	gtk_widget_show(combo);

	bbox = gtk_hbutton_box_new();
	gtk_box_pack_start(GTK_BOX(vbox), bbox, FALSE, FALSE, 0);
	gtk_widget_show(bbox);
	gtk_button_box_set_layout(GTK_BUTTON_BOX(bbox), GTK_BUTTONBOX_END);
	gtk_button_box_set_spacing(GTK_BUTTON_BOX(bbox), 5);

	ok = gtk_button_new_with_label(_("OK"));
	gtk_signal_connect(GTK_OBJECT(ok), "clicked", GTK_SIGNAL_FUNC(util_add_url_callback), GTK_COMBO(combo)->entry);
	gtk_signal_connect(GTK_OBJECT(ok), "clicked", ok_func, GTK_COMBO(combo)->entry);

	GTK_WIDGET_SET_FLAGS(ok, GTK_CAN_DEFAULT);
	gtk_widget_grab_default(ok);
	gtk_box_pack_start(GTK_BOX(bbox), ok, FALSE, FALSE, 0);
	gtk_widget_show(ok);

	if (enqueue_func)
	{
		/* I18N: "Enqueue" here means "Add to playlist" */
		enqueue = gtk_button_new_with_label(_("Enqueue"));
		gtk_signal_connect(GTK_OBJECT(enqueue), "clicked", GTK_SIGNAL_FUNC(util_add_url_callback), GTK_COMBO(combo)->entry);
		gtk_signal_connect(GTK_OBJECT(enqueue), "clicked", enqueue_func, GTK_COMBO(combo)->entry);
		GTK_WIDGET_SET_FLAGS(enqueue, GTK_CAN_DEFAULT);
		gtk_box_pack_start(GTK_BOX(bbox), enqueue, FALSE, FALSE, 0);
		gtk_widget_show(enqueue);
	}

	cancel = gtk_button_new_with_label(_("Cancel"));
	gtk_signal_connect_object(GTK_OBJECT(cancel), "clicked", GTK_SIGNAL_FUNC(gtk_widget_destroy), GTK_OBJECT(win));
	GTK_WIDGET_SET_FLAGS(cancel, GTK_CAN_DEFAULT);
	gtk_box_pack_start(GTK_BOX(bbox), cancel, FALSE, FALSE, 0);
	gtk_widget_show(cancel);

	gtk_widget_show(vbox);
	return win;
}

static void filebrowser_changed(GtkFileSelection * filesel)
{
	GList *list, *node;
	char *filename = gtk_file_selection_get_filename(filesel);

	if ((list = input_scan_dir(filename)) != NULL)
	{
		/*
		 * We enter a directory that has been "hijacked" by an
		 * input-plugin. This is used by the CDDA plugin
		 */
		char *current = "./", *parent = "../";

		gtk_clist_clear(GTK_CLIST(filesel->dir_list));
		gtk_clist_append(GTK_CLIST(filesel->dir_list), &current);
		gtk_clist_append(GTK_CLIST(filesel->dir_list), &parent);

		gtk_clist_freeze(GTK_CLIST(filesel->file_list));
		gtk_clist_clear(GTK_CLIST(filesel->file_list));
		node = list;
		while (node)
		{
			gtk_clist_append(GTK_CLIST(filesel->file_list),
					 (gchar **) & node->data);
			g_free(node->data);
			node = g_list_next(node);
		}
		gtk_clist_thaw(GTK_CLIST(filesel->file_list));
		g_list_free(list);
	}
}

static int filebrowser_idle_changed(gpointer data)
{
	GDK_THREADS_ENTER();
	filebrowser_changed(GTK_FILE_SELECTION(data));
	GDK_THREADS_LEAVE();

	return FALSE;
}

static void filebrowser_entry_changed(GtkEditable *entry, gpointer data)
{
	char *text = gtk_entry_get_text(GTK_ENTRY(entry));

	if (!text || !(*text))
		filebrowser_changed(GTK_FILE_SELECTION(data));
}

static void filebrowser_dir_activated(GtkTreeView *tree, GtkTreePath *path,
					GtkTreeViewColumn *column, gpointer data)
{
	gtk_idle_add(filebrowser_idle_changed, data);
}

gboolean util_filebrowser_is_dir(GtkFileSelection * filesel)
{
	char *text;
	struct stat buf;
	gboolean retv = FALSE;

	text = g_strdup(gtk_file_selection_get_filename(filesel));
	if (strlen(text) == 0)
	{
		/*
		 * This is a weird special case.  If the "current" dir
		 * don't exist, gtk_file_selection_get_filename()
		 * return an empty string, even if the user typed in a
		 * dir.
		 */
		g_free(text);
		text = g_strdup(gtk_entry_get_text(GTK_ENTRY(filesel->selection_entry)));
	}

	if ((stat(text, &buf) == 0 && S_ISDIR(buf.st_mode)) || strlen(text) == 0)
	{
		/* Selected directory */
		int len = strlen(text);
		if (len > 3 && !strcmp(text + len - 4, "/../"))
		{
			if (len == 4)
				/* At the root already */
				*(text + len - 3) = '\0';
			else
			{
				char *ptr;
				*(text + len - 4) = '\0';
				ptr = strrchr(text, '/');
				*(ptr + 1) = '\0';
			}
		}
		else if (len > 2 && !strcmp(text + len - 3, "/./"))
			*(text + len - 2) = '\0';
		gtk_file_selection_set_filename(filesel, text);
		retv = TRUE;
	}
	g_free(text);
	return retv;
}

static void filebrowser_add_files(GtkFileSelection * filesel)
{
	gchar **filenames;
	const gchar *filename;
	gchar *directory;
	gint i;

	filenames = gtk_file_selection_get_selections(filesel);
	filename = filenames[0] ? filenames[0] :
		gtk_file_selection_get_filename(filesel);

	if (cfg.filesel_path)
		g_free(cfg.filesel_path);
	directory = g_path_get_dirname(filename);
	cfg.filesel_path = g_strconcat(directory, "/", NULL);
	g_free(directory);

	if (filenames[0])
	{
		for (i = 0; filenames[i] != NULL; i++)
			playlist_add(filenames[i]);
	}
	else if (filename[0] && filename[strlen(filename) - 1] != '/')
		playlist_add((gchar *) filename);

	gtk_file_selection_set_filename(filesel, "");
	g_strfreev(filenames);
	playlistwin_update_list();
}

static void filebrowser_add(GtkWidget * w, GtkWidget * filesel)
{
	if (util_filebrowser_is_dir(GTK_FILE_SELECTION(filesel)))
		return;
	gtk_widget_hide(filesel);
	filebrowser_add_files(GTK_FILE_SELECTION(filesel));
	gtk_widget_destroy(filesel);
}

static void filebrowser_play(GtkWidget * w, GtkWidget * filesel)
{
	if (util_filebrowser_is_dir(GTK_FILE_SELECTION(filesel)))
		return;
	playlist_clear();
	gtk_widget_hide(filesel);
	filebrowser_add_files(GTK_FILE_SELECTION(filesel));
	gtk_widget_destroy(filesel);
	playlist_play();
}

static void filebrowser_add_selected_files(GtkWidget * w, gpointer data)
{
	GtkFileSelection *filesel = GTK_FILE_SELECTION(data);

	filebrowser_add_files(filesel);
	gtk_tree_selection_unselect_all(
		gtk_tree_view_get_selection(GTK_TREE_VIEW(filesel->file_list)));

	/*HACK*/
	gtk_entry_set_text(GTK_ENTRY(filesel->selection_entry), "");
}

static void filebrowser_add_all_files(GtkWidget * w, gpointer data)
{
	GtkFileSelection *filesel = GTK_FILE_SELECTION(data);
	GtkTreeSelection *selection;

	selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(filesel->file_list));
	gtk_tree_selection_select_all(selection);
	filebrowser_add_files(filesel);
	gtk_tree_selection_unselect_all(selection);

	gtk_entry_set_text(GTK_ENTRY(filesel->selection_entry), "");
}

GtkWidget * util_create_filebrowser(gboolean play_button)
{
	GtkWidget *filebrowser, *bbox, *add_selected, *add_all, *label, *button;
	GtkFileSelection *fb;
	void (*sf)(GtkWidget *, GtkWidget *);
	char *title;

	if (play_button)
		title = _("Play files");
	else
		title = _("Load files");

	filebrowser = gtk_file_selection_new(title);
	fb = GTK_FILE_SELECTION(filebrowser);

	gtk_file_selection_set_select_multiple(fb, TRUE);
	gtk_signal_connect(GTK_OBJECT(fb->selection_entry), "changed",
			   GTK_SIGNAL_FUNC(filebrowser_entry_changed), filebrowser);
	gtk_signal_connect(GTK_OBJECT(fb->dir_list), "row-activated",
			   GTK_SIGNAL_FUNC(filebrowser_dir_activated), filebrowser);
	if (play_button)
		sf = filebrowser_play;
	else
		sf = filebrowser_add;
	gtk_signal_connect(GTK_OBJECT(fb->ok_button),
			   "clicked", GTK_SIGNAL_FUNC(sf), filebrowser);
	gtk_signal_connect_object(GTK_OBJECT(fb->cancel_button), "clicked",
				  GTK_SIGNAL_FUNC(gtk_widget_destroy),
				  GTK_OBJECT(filebrowser));

	if (cfg.filesel_path)
		gtk_file_selection_set_filename(fb, cfg.filesel_path);
	bbox = gtk_hbutton_box_new();
	gtk_button_box_set_layout(GTK_BUTTON_BOX(bbox), GTK_BUTTONBOX_END);
	gtk_button_box_set_spacing(GTK_BUTTON_BOX(bbox), 0);
	gtk_box_pack_end(GTK_BOX(fb->action_area), bbox, TRUE, TRUE, 0);
	add_selected  = gtk_button_new_with_label(_("Add selected files"));
	gtk_box_pack_start(GTK_BOX(bbox), add_selected, FALSE, FALSE, 0);
	gtk_signal_connect(GTK_OBJECT(add_selected), "clicked",
			   GTK_SIGNAL_FUNC(filebrowser_add_selected_files), filebrowser);
	add_all = gtk_button_new_with_label(_("Add all files in directory"));
	gtk_box_pack_start(GTK_BOX(bbox), add_all, FALSE, FALSE, 0);
	gtk_signal_connect(GTK_OBJECT(add_all), "clicked",
			   GTK_SIGNAL_FUNC(filebrowser_add_all_files), filebrowser);
	gtk_widget_show_all(bbox);

	/*
	 * Change the Cancel buttons caption to Close.
	 */

	label = gtk_label_new(_("Close"));
	gtk_misc_set_alignment(GTK_MISC(label), 0.5, 0.5);
	gtk_container_remove(GTK_CONTAINER(fb->cancel_button),
			     GTK_BIN(fb->cancel_button)->child);
	gtk_container_add(GTK_CONTAINER(fb->cancel_button), label);
	gtk_widget_show(label);

	/*
	 * Change the OK buttons caption to Add or Play.
	 */

	if (play_button)
		label = gtk_label_new(_("Play"));
	else
		label = gtk_label_new(_("Add"));
	gtk_misc_set_alignment(GTK_MISC(label), 0.5, 0.5);
	gtk_container_remove(GTK_CONTAINER(fb->ok_button),
			     GTK_BIN(fb->ok_button)->child);
	gtk_container_add(GTK_CONTAINER(fb->ok_button), label);
	gtk_widget_show(label);

	/* if (play_button)
	{
		GtkArg arg;

		 *
		 * The amount of fiddling we do with the filesel
		 * internals are starting to get ridicolous.  Maybe we
		 * should copy the entire filesel code instead.
		 *
		arg.name = "GtkWidget::parent";
		gtk_object_arg_get(GTK_OBJECT(fb->ok_button), &arg, NULL);
		button = gtk_button_new_with_label(_("Add"));
		gtk_signal_connect(GTK_OBJECT(button), "clicked",
				   filebrowser_add, filebrowser);
		GTK_WIDGET_SET_FLAGS(button, GTK_CAN_DEFAULT);
		gtk_box_pack_start(GTK_BOX(arg.d.object_data),
				   button, TRUE, TRUE, 0);
		gtk_box_reorder_child(GTK_BOX(arg.d.object_data), button, 1);
		gtk_widget_show(button);
	} */

	gtk_widget_show(filebrowser);
	return filebrowser;
}

/*
 * Rewrite a fully-specified XLFD with its pixel size (field 7) and point
 * size (field 8, decipoints) scaled to scale/100. The X server derives
 * the actual bitmap size from the point size and resolution, so both
 * fields must move together. Returns NULL when the name is not a fully
 * specified XLFD (an alias such as "fixed" or a wildcard pattern), or
 * when scale is 100; the caller then loads the name unchanged.
 */
static gchar *util_font_scale_xlfd(const gchar *name, gint scale)
{
	gchar **fields;
	gchar *scaled = NULL;
	gchar *pixel_str, *point_str;
	gchar *end;
	glong pixel, point;
	guint n_fields;

	fields = g_strsplit(name, "-", 0);
	n_fields = g_strv_length(fields);
	/*
	 * A full XLFD starts with a dash and has 14 fields; the
	 * registry-encoding field may contain dashes, so only require
	 * the count lower bound. Fields: ""(0) foundry(1) family(2)
	 * weight(3) slant(4) setwidth(5) add-style(6) pixel(7) point(8).
	 */
	if (n_fields < 14 || fields[0][0] != '\0')
		goto out;

	pixel = strtol(fields[7], &end, 10);
	if (end == fields[7] || *end != '\0' || pixel < 1)
		goto out;
	point = strtol(fields[8], &end, 10);
	if (end == fields[8] || *end != '\0' || point < 1)
		goto out;

	pixel = MAX((pixel * scale + 50) / 100, 1);
	point = MAX((point * scale + 50) / 100, 1);
	pixel_str = g_strdup_printf("%ld", pixel);
	point_str = g_strdup_printf("%ld", point);
	g_free(fields[7]);
	g_free(fields[8]);
	fields[7] = pixel_str;
	fields[8] = point_str;
	scaled = g_strjoinv("-", fields);

out:
	g_strfreev(fields);
	return scaled;
}

/*
 * Scale a font name, which may be a single XLFD or a comma-separated
 * fontset string. Each XLFD entry scales independently; aliases (e.g.
 * "fixed") pass through unscaled. Returns NULL when nothing changes
 * (scale of 100, or an unscaleable name).
 */
gchar *util_font_scale_name(const gchar *name, gint scale)
{
	gchar **entries;
	gchar *entry_scaled;
	gint i;

	g_return_val_if_fail(name != NULL, NULL);

	if (scale < XMMS_MIN_PLAYLIST_FONT_SCALE)
		scale = XMMS_MIN_PLAYLIST_FONT_SCALE;
	else if (scale > XMMS_MAX_PLAYLIST_FONT_SCALE)
		scale = XMMS_MAX_PLAYLIST_FONT_SCALE;
	if (scale == 100)
		return NULL;

	if (!strchr(name, ','))
		return util_font_scale_xlfd(name, scale);

	entries = g_strsplit(name, ",", 0);
	for (i = 0; entries[i] != NULL; i++)
	{
		entry_scaled = util_font_scale_xlfd(entries[i], scale);
		if (entry_scaled)
		{
			g_free(entries[i]);
			entries[i] = entry_scaled;
		}
	}
	return g_strjoinv(",", entries);
}

const gchar *util_font_resolve_default(const gchar *name)
{
	if (!name)
		return NULL;
	if (!strcmp(name, XMMS_LEGACY_PLAYLIST_FONT) ||
	    !strcmp(name, XMMS_INTERIM_PLAYLIST_FONT) ||
	    !strcmp(name, XMMS_INTERIM_FIXED_PLAYLIST_FONT) ||
	    !strcmp(name, XMMS_INTERIM_PROPORTIONAL_PLAYLIST_FONT) ||
	    !strcmp(name, XMMS_INTERIM_SEMICONDENSED_PLAYLIST_FONT) ||
	    !strcmp(name, XMMS_INTERIM_LATIN1_PLAYLIST_FONT) ||
	    !strcmp(name, XMMS_DEFAULT_PLAYLIST_FONT))
		return XMMS_DEFAULT_PLAYLIST_FONT;
	if (!strcmp(name, XMMS_LEGACY_MAINWIN_FONT) ||
	    !strcmp(name, XMMS_INTERIM_MAINWIN_FONT) ||
	    !strcmp(name, XMMS_INTERIM_FIXED_MAINWIN_FONT) ||
	    !strcmp(name, XMMS_INTERIM_PROPORTIONAL_MAINWIN_FONT) ||
	    !strcmp(name, XMMS_INTERIM_LATIN1_MAINWIN_FONT) ||
	    !strcmp(name, XMMS_DEFAULT_MAINWIN_FONT))
		return XMMS_DEFAULT_MAINWIN_FONT;
	return NULL;
}

/*
 * HiDPI snap for the known defaults. Bitmap XLFDs cannot upscale, so
 * at skin scales of 2x and above the naive rewrite of the 6x12
 * default asks for a 24px semicondensed that no font ships (the
 * family tops out at 13px). The 10x20 fixed font is the largest real
 * bitmap font and exists in both encodings. Custom font strings never
 * snap; their callers retry unscaled instead.
 */
const gchar *util_font_snap_default(const gchar *canonical, gint scale_percent)
{
	if (canonical && !strcmp(canonical, XMMS_DEFAULT_PLAYLIST_FONT) &&
	    scale_percent >= 200)
		return XMMS_HIDPI_PLAYLIST_FONT;
	return NULL;
}

/*
 * Bitmap display filter: rewrite typographic punctuation that the X11
 * UTF-8 locale conversion folds into ISO8859-1 C1 bytes — where the
 * bitmap fixed fonts' glyphs vary in quality by size (the 10x20 draws
 * U+2019 as a cent-sign-like mark) — into their ASCII counterparts.
 * The skinned UI draws with classic bitmap fixed fonts, so ASCII
 * punctuation is the native look; the underlying strings keep their
 * real characters, this only affects what is drawn. Everything else,
 * including all other valid UTF-8, passes through untouched.
 */
gchar *util_filter_text(const gchar *text)
{
	static const struct
	{
		const gchar from[3];
		const char to;
	} map[] = {
		{ "\xe2\x80\x98", '\'' }, /* ‘ */
		{ "\xe2\x80\x99", '\'' }, /* ’ */
		{ "\xe2\x80\x9a", ','  }, /* ‚ */
		{ "\xe2\x80\x9c", '"'  }, /* “ */
		{ "\xe2\x80\x9d", '"'  }, /* ” */
		{ "\xe2\x80\x9e", '"'  }, /* „ */
		{ "\xe2\x80\x93", '-'  }, /* – */
		{ "\xe2\x80\x94", '-'  }, /* — */
		{ "\xe2\x88\x92", '-'  }, /* − */
	};
	GString *out;
	const guchar *p;
	gboolean replaced;
	guint i;

	if (!text)
		return NULL;

	out = g_string_sized_new(strlen(text) + 8);
	for (p = (const guchar *) text; *p; p++)
	{
		replaced = FALSE;
		if (*p == 0xe2 && p[1] && p[2])
		{
			if (!memcmp(p, "\xe2\x80\xa6", 3)) /* … */
			{
				g_string_append(out, "...");
				p += 2;
				continue;
			}
			for (i = 0; i < G_N_ELEMENTS(map); i++)
			{
				if (!memcmp(p, map[i].from, 3))
				{
					g_string_append_c(out, map[i].to);
					p += 2;
					replaced = TRUE;
					break;
				}
			}
		}
		if (!replaced)
			g_string_append_c(out, *p);
	}
	return g_string_free(out, FALSE);
}

/*
 * GDK reports, per fontset load, every legacy charset the locale
 * declares required (ISO8859-2..15, KOI8-R, JISX0208, KSC5601,
 * GB2312, ...) that the fontset lacks. With the deliberate two-charset
 * Unicode defaults that noise is pure log spam: no installable font
 * set covers all of them at these sizes, and rendering of practical
 * text is unaffected (specs/2026-11-29-unicode-fontset-defaults.md).
 * gdk_fontset_load_for_display() emits these via g_printerr, which
 * bypasses the g_log machinery entirely (no log handler or writer sees
 * them), so install a filtering printerr handler once: swallow exactly
 * the charset reports, forward everything else to the previous
 * handler (or stderr, GLib's default).
 */
static GPrintFunc util_prev_printerr_handler;
static gboolean util_printerr_installed;

static void util_gdk_charset_printerr(const gchar *message)
{
	if (strstr(message, "does not support all the required character sets") ||
	    strstr(message, "(Missing character set"))
		return;
	if (util_prev_printerr_handler)
		util_prev_printerr_handler(message);
	else
		fputs(message, stderr);
}

static GdkFont *util_fontset_load(const gchar *name)
{
	if (!util_printerr_installed)
	{
		util_printerr_installed = TRUE;
		util_prev_printerr_handler =
			g_set_printerr_handler(util_gdk_charset_printerr);
	}
	return gdk_fontset_load(name);
}

/*
 * Load a font honouring the use_fontsets preference, without any
 * fallback rewriting. Returns NULL when nothing loads; callers decide
 * on fallbacks (snap ladder, unscaled retry, classic "fixed").
 */
GdkFont *util_font_try_load(const gchar *name)
{
	GdkFont *font = NULL;

	if (!name || !*name)
		return NULL;

	if (cfg.use_fontsets)
	{
		font = util_fontset_load(name);
		if (!font)
			font = gdk_font_load(name);
	}
	else
	{
		font = gdk_font_load(name);
		if (!font)
			font = util_fontset_load(name);
	}
	return font;
}

GdkFont *util_font_load(char *name)
{
	GdkFont *font;
	const gchar *default_name;

	/* Migrate the historical defaults to the current one. */
	default_name = util_font_resolve_default(name);
	font = util_font_try_load(default_name ? default_name : name);

	if (!font)
	{
		g_warning("Failed to open font: \"%s\".", name);
		font = gdk_font_load("fixed");
	}

	return font;
}

#ifdef ENABLE_NLS
char* util_menu_translate(const char *path, void *func_data)
{
	char *translation = gettext(path);

	if (!translation || *translation != '/')
	{
		g_warning("Bad translation for menupath: %s", path);
		translation = (char*) path;
	}

	return translation;
}
#endif

void util_set_cursor(GtkWidget *window)
{
	static GdkCursor *cursor;

	if (!window)
	{
		if (cursor)
		{
			gdk_cursor_destroy(cursor);
			cursor = NULL;
		}
		return;
	}
	if (!cursor)
		cursor = gdk_cursor_new(GDK_LEFT_PTR);

	gdk_window_set_cursor(window->window, cursor);
}

void util_dump_menu_rc(void)
{
	/* TODO use https://developer.gnome.org/gtk2/stable/gtk2-Resource-Files.html ?
	char *filename = g_strconcat(g_get_home_dir(), "/.xmms/menurc", NULL);
	gtk_item_factory_dump_rc(filename, NULL, FALSE);
	g_free(filename);
	*/
}

void util_read_menu_rc(void)
{
	/* TODO use https://developer.gnome.org/gtk2/stable/gtk2-Resource-Files.html ?
	char *filename = g_strconcat(g_get_home_dir(), "/.xmms/menurc", NULL);
	gtk_item_factory_parse_rc(filename);
	g_free(filename);
	*/
}

void util_dialog_keypress_cb(GtkWidget *w, GdkEventKey *event, gpointer data)
{
	if (event && event->keyval == GDK_Escape)
		gtk_widget_destroy(w);
}

/* Strict Xft.dpi value parse: unusable values fall back to the default
 * 96 DPI instead of triggering HiDPI scaling. */
gint util_xft_dpi_parse(const gchar *value)
{
	gdouble dpi;
	gchar *end;
	gchar *trimmed;
	gboolean usable;

	if (value == NULL)
		return XMMS_DEFAULT_DPI;

	trimmed = g_strstrip(g_strdup(value));
	dpi = g_ascii_strtod(trimmed, &end);
	usable = (end != trimmed && *end == '\0' &&
		  dpi > 0 && dpi <= XMMS_MAX_SANE_DPI);
	g_free(trimmed);

	if (!usable)
		return XMMS_DEFAULT_DPI;

	return (gint) (dpi + 0.5);
}

gint util_xft_dpi_from_rdb(const gchar *rdb)
{
	XrmDatabase database;
	gchar *type;
	XrmValue value;
	gint dpi = XMMS_DEFAULT_DPI;

	if (rdb == NULL)
		return dpi;

	XrmInitialize();
	database = XrmGetStringDatabase((char *) rdb);
	if (database != NULL)
	{
		if (XrmGetResource(database, "Xft.dpi", "Xft.Dpi",
				   &type, &value) &&
		    value.addr != NULL && value.size > 0)
			dpi = util_xft_dpi_parse(value.addr);
		XrmDestroyDatabase(database);
	}

	return dpi;
}

gint util_get_xft_dpi(void)
{
	Display *display;
	gint dpi;

	display = XOpenDisplay(NULL);
	if (display == NULL)
		return XMMS_DEFAULT_DPI;
	dpi = util_xft_dpi_from_rdb(XResourceManagerString(display));
	XCloseDisplay(display);

	return dpi;
}

/* Continuous size coefficient for a display resolution relative to
 * the QHD baseline, where the classic 1x skinned UI is the accepted
 * default (3840x2160 yields 1.5, 2560x1440 yields 1.0). The tighter
 * axis wins so unusual aspect ratios do not over-scale. */
gdouble util_skin_coefficient_for_resolution(gint width, gint height)
{
	gdouble by_width = width / (gdouble) XMMS_SKIN_BASE_WIDTH;
	gdouble by_height = height / (gdouble) XMMS_SKIN_BASE_HEIGHT;

	return MIN(by_width, by_height);
}

/* Maps a size coefficient onto an integer skin scale (1x up to
 * XMMS_SKIN_MAX_SCALE), so 1.5 rounds up to 2 and 2.5 to 3;
 * coefficients beyond the renderer cap saturate. */
gint util_skin_scale_for_coefficient(gdouble coefficient)
{
	gint scale = (gint) (coefficient + 0.5);

	return CLAMP(scale, 1, XMMS_SKIN_MAX_SCALE);
}

gint util_skin_scale_for_dpi(gint dpi)
{
	return util_skin_scale_for_coefficient(dpi / (gdouble) XMMS_DEFAULT_DPI);
}

/* Automatic startup scale for a display: the strongest of the
 * display-resolution and Xft.dpi signals decides, so a desktop that
 * reports no (or too low a) DPI still scales up on a framebuffer
 * well above the QHD baseline. */
gint util_skin_scale_for_display(gint width, gint height, gint dpi)
{
	gdouble resolution = util_skin_coefficient_for_resolution(width, height);
	gdouble by_dpi = dpi / (gdouble) XMMS_DEFAULT_DPI;

	return util_skin_scale_for_coefficient(MAX(resolution, by_dpi));
}
