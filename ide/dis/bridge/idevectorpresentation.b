# Selection presentation serialization, independent of source/history ownership.


# Build only a dirty overlay; retain the unchanged source string by reference.
# doc belongs to one pane. No callbacks, I/O or shared mutable worker state occurs.
# The source prefix is copied once per geometry identity, never per Snapshot.
presentation(doc: ref Document, paired: int)
{
    if (doc.presentation == nil) {
        doc.presentation = ref Presentation(nil,-1,-2,1,"","","","",0,"",nil,0);
    }
    p := doc.presentation;
    expanded := paired && doc.tool == Nodes && len p.overlay == 32 && p.portable == "";
    partial := selectionof(doc) != nil;
    if (p.dirty && !partial && p.mode != -1 && !expanded && presentationreuse(doc,p)) {
        return;
    }
    if (p.base != doc.shapes) {
        p.base = doc.shapes;
        p.paths = doc.wirebody[8:];
        p.dirty = 1;
    }
    selected := -1;
    if (doc.edit != nil) {
        selected = doc.edit.selected;
    }
    if (p.tool != doc.tool || p.selected != selected || (p.mode == -1) != partial) {
        p.dirty = 1;
    }
    if (!p.dirty && !expanded) {
        return;
    }
    overlay := editoverlay(doc);
    p.overlay = "";
    p.portable = "";
    p.plan = "";
    count := len doc.shapes;
    if (overlay != nil) {
        p.plan = editplan(doc);
        bytes: array of byte;
        if (p.plan != "" && doc.tool == Nodes) {
            # The native generic binding renderer reconstructs decorations from
            # copied values. Do not serialize thousands of redundant coordinates.
            bytes = array[32] of byte;
            putword(bytes,0,overlay.color);
            putword(bytes,8,overlay.width);
            putword(bytes,16,overlay.fill);
            putword(bytes,24,len overlay.nodes);
            if (paired) {
                expandedbytes := array[32+(40+16*doc.wirecubic)*len overlay.nodes] of byte;
                wireoverlay(doc, expandedbytes, overlay, selected);
                p.portable = string expandedbytes;
            }
        } else {
            bytes = array[32+(40+16*doc.wirecubic)*len overlay.nodes] of byte;
            wireoverlay(doc, bytes, overlay, selected);
        }
        p.overlay = string bytes;
        count++;
    }
    header := array[8] of byte;
    putword(header,0,count);
    p.count = string header;
    p.selection = nil;
    p.mode = 0;
    if (doc.edit != nil) {
        p.selection = array[len doc.edit.mask] of int;
        p.selection[0:] = doc.edit.mask;
        p.mode = doc.edit.mode;
    }
    if (partial) {
        p.mode = -1;
    }
    p.tool = doc.tool;
    p.selected = selected;
    p.dirty = 0;
    if (p.builds < 2147483647) {
        p.builds++;
    }
}


# EN: Select and Nodes overlays start with an exact copy of the selected path.
# Reuse its immutable wire bytes and encode only the new handles. Fall back for
# zoom boxes and selections too large to include their contour.
# RU: У выделения и узлов начало обводки повторяет выбранный путь. Скопировать
# готовые байты и записать только ручки. Рамки без контура кодировать полностью.
wireoverlay(doc: ref Document, bytes: array of byte, overlay: ref Shape, selected: int)
{
    if (doc.wired == doc.shapes && selected >= 0 && selected < len doc.shapes &&
        (doc.tool == Select || doc.tool == Nodes)) {
        count := len doc.shapes[selected].nodes;
        if (count >= 8 && count <= len overlay.nodes) {
            checkwork(doc.work);
            stride := 40+16*doc.wirecubic;
            start := 8+32;
            for (i := 0; i < selected; i++) {
                start += 32 + stride*len doc.shapes[i].nodes;
            }
            putword(bytes, 0, overlay.color);
            putword(bytes, 8, overlay.width);
            putword(bytes, 16, overlay.fill);
            putword(bytes, 24, len overlay.nodes);
            bytes[32:] = array of byte doc.wirebody[start:start+stride*count];
            wirenodes(bytes, 32+stride*count, overlay.nodes, count, doc.wirecubic, doc.work);
            return;
        }
    }
    wireshape(bytes, 0, overlay, doc.wirecubic, doc.work);
}


include "idevectoroverlaycache.b";
