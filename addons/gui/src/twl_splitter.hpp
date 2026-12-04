#pragma once

class TSplitterB : public TEventWindow
{
protected:
	int m_split{};
	int m_new_size{};
	bool m_line_visible = false;
	bool m_down = false;
	bool m_vertical = false;
	HDC m_line_dc{};
	TWin* m_control{};
	TWin* m_form{};
	static Point m_start;

public:
	TSplitterB(TWin* parent, TWin* control, int thick = 4);

	// overrides
	void mouse_down(Point& pt) override;
	void mouse_move(Point& pt) override;
	void mouse_up(Point& pt) override;

protected:
	virtual void on_resize(const Rect& rt) const;
	void paint(TDC* dc) override;

private:
	void update_cursor();
	void draw_line();
	void update_size(short xx, short yy);
};

class TSplitter : public TSplitterB
{
public:
	TSplitter(TEventWindow* parent, TWin* control);
	void on_resize(const Rect& rt) const override;
};
