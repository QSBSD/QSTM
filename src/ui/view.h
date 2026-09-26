#ifndef QSTM_VIEW_H
#define QSTM_VIEW_H

void redraw(void);
int row_at(int y);    /* index into g.v for a window y coordinate, or -1 */
int col_at(int x);     /* column index (0..8) for a window x coordinate in the header row, or -1 */
int search_field_x(void); /* left edge of the search box, for hit-testing in mouse.c */
#endif
