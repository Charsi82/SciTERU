// twl_splitter.cpp
#include <Windows.h>
#include <list> 
#include <string>
#include <vector>
#include <memory>

#include "twl.hpp"
#include "twl_splitter.hpp"

Point TSplitterB::m_start{};
extern COLORREF SplitterColor;

TSplitterB::TSplitterB(TWin* parent, TWin* control, int thick /* = 3*/)
	: TEventWindow(nullptr, parent, 0, true), m_control(control), m_form(parent)
{
	// we take our alignment from the control which we're abutting...
	align(control->align(), thick);
	m_vertical = !(align() == Alignment::alLeft || align() == Alignment::alRight);
}

void TSplitterB::update_cursor()
{
	cursor(m_vertical ? CursorType::SIZE_VERT : CursorType::SIZE_HORZ);
}

void TSplitterB::mouse_down(Point& pt)
{
	m_start = pt;
	update_cursor();

	// allocate ourselves a DC to draw the line, and draw it. 
	update_size((short)pt.x, (short)pt.y);
	m_line_dc = ::GetDCEx(m_form->handle(), {}, DCX_CACHE | DCX_CLIPSIBLINGS | DCX_LOCKWINDOWUPDATE);
	draw_line();

	// capture the mouse
	m_down = true;
	mouse_capture(true);
}

void TSplitterB::mouse_move(Point& pt)
{
	update_cursor();
	if (m_down)
	{
		draw_line();
		update_size((short)pt.x, (short)pt.y);
		draw_line();
	}
}

void TSplitterB::mouse_up(Point& pt)
{
	// release the mouse
	m_down = false;
	mouse_capture(false);

	Rect rt;
	m_control->get_rect(rt, true);
	int w = rt.width(), h = rt.height();
	switch (align())
	{
	case Alignment::alLeft:
		w = m_new_size;
		break;

	case Alignment::alTop:
		h = m_new_size;
		break;

	case Alignment::alRight:
		rt.left += (w - m_new_size);
		w = m_new_size;
		break;

	case Alignment::alBottom:
		rt.top += (h - m_new_size);
		h = m_new_size;
		break;

	default:
		break;
	}
	if (m_line_visible) draw_line();
	::ReleaseDC(m_form->handle(), m_line_dc);
	rt.right = rt.left + w;
	rt.bottom = rt.top + h;
	on_resize(rt);
}

void TSplitterB::on_resize(const Rect& rt) const
{
	m_control->resize(rt);
}

void TSplitterB::update_size(short xx, short yy)
{
	if (m_vertical)
		m_split = yy - m_start.y;
	else
		m_split = xx - m_start.x;

	switch (align())
	{
	case Alignment::alLeft:  m_new_size = m_control->width() + m_split; break;
	case Alignment::alRight: m_new_size = m_control->width() - m_split; break;
	case Alignment::alTop:   m_new_size = m_control->height() + m_split; break;
	case Alignment::alBottom:m_new_size = m_control->height() - m_split; break;
	default: m_new_size = 0; break;
	}

}

void TSplitterB::draw_line()
{
	Rect rt;
	get_rect(rt, true);
	int w = rt.width();
	int h = rt.height();
	m_line_visible = !m_line_visible;
	if (m_vertical)
		rt.top += m_split;
	else
		rt.left += m_split;

	//::PatBlt(m_line_dc, rt.left, rt.top, w, h, PATINVERT);
	const byte r = 255-GetRValue(SplitterColor);
	const byte g = 255-GetGValue(SplitterColor);
	const byte b = 255-GetBValue(SplitterColor);
	auto brush = CreateSolidBrush(RGB(r,g,b));
	SelectObject(m_line_dc, brush);
	::PatBlt(m_line_dc, rt.left, rt.top, w, h, PATINVERT);
	DeleteObject(brush);
}

#include "twl_tdc.hpp"
void TSplitterB::paint(TDC* dc)
{
	Rect rt(this);
	dc->set_pen(SplitterColor, 1, PS_SOLID);
	dc->rectangle(rt);
}

TSplitter::TSplitter(TEventWindow* parent, TWin* control)
	: TSplitterB(parent, control)
{
	parent->add(this);
}

void TSplitter::on_resize(const Rect& rt) const
{
	TSplitterB::on_resize(rt);
	m_form->send_msg(WM_SIZE);
	m_form->invalidate();
}
