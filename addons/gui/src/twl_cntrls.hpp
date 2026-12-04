// TWL_CNTRLS.H
//////// Wrappers around Windows Controls //////
#pragma once

class TControl : public TWin
{
	//TFont* m_font{};
public:
	TControl(TEventWindow* parent, const wchar_t* classname, const wchar_t* caption, DWORD style = 0);
	void calc_size();
	//void set_font(TFont* fnt);
protected:
	virtual void calc_size_imp();
};

class THasIconCtrl
{
public:
	virtual void set_icon(const wchar_t* mod, int icon_id) = 0;
	virtual void set_bitmap(const wchar_t* file) = 0;
};

class TLabel : public TControl, public THasIconCtrl
{
public:
	TLabel(TEventWindow* parent, DWORD style, const wchar_t* caption);
	void set_text(const wchar_t* caption) override;
	void set_icon(const wchar_t* file, int icon_idx) override;
	void set_bitmap(const wchar_t* file) override;
};

class TEdit : public TControl
{
public:
	TEdit(TEventWindow* parent, const wchar_t* caption, DWORD style = 0);
	void set_selection(int start, int finish);
};

class TProgressControl : public TControl
{
public:
	TProgressControl(TEventWindow* parent, bool vertical, bool hasborder, bool smooth, bool smoothrevers);
	void set_range(int from, int to);
	void set_pos(int to);
	void set_step(int step);
	void go();
	void get_range(int& low, int& hi);
};

class TComboBox : public TControl
{
public:
	TComboBox(TEventWindow* parent, DWORD style);
	void reset();
	int add_string(const wchar_t* str);
	void insert_string(int id, const wchar_t* str);
	int remove_item(int id);
	int find_string(int id, const wchar_t* str);
	std::wstring get_item_text(int id);
	void set_data(int id, int data);
	int get_data(int id);
	void set_height(int nsize);
	void set_cursel(int id);
	int get_cursel();
	int count();
};

class TButtonBase : public TControl
{
public:
	TButtonBase(TEventWindow* parent, const wchar_t* caption, DWORD style = BS_PUSHBUTTON);
	void check(int state);
	int check() const;

protected:
	void calc_size_imp() override;
};

class TButton : public TButtonBase, public THasIconCtrl
{
public:
	TButton(TEventWindow* parent, const wchar_t* caption, bool defpushbutton);
	void set_icon(const wchar_t* path, int icon_idx) override;
	void set_bitmap(const wchar_t* path) override;

private:
	void calc_size_imp() override;
};

class TCheckBox : public TButtonBase
{
public:
	TCheckBox(TEventWindow* parent, const wchar_t* caption, bool is3state = false);
};

class TRadioButton : public TButtonBase
{
public:
	TRadioButton(TEventWindow* parent, const wchar_t* caption, bool stop_group);
};

class TGroupBox : public TControl
{
public:
	TGroupBox(TEventWindow* parent, const wchar_t* caption, DWORD text_align);
};

class TListBox : public TControl
{
public:
	TListBox(TEventWindow* parent, bool is_sorted = false);
	void add(const wchar_t* str, int data = 0);
	void insert(int i, const wchar_t* str);
	void remove(int i);
	void clear();
	//void redraw(bool on);
	int  count();
	void selected(int idx);
	int  selected() const;
	std::wstring get_text(int idx);
	size_t get_textlen(int idx);
	void  set_data(int i, int data);
	int get_data(int i);

private:
	virtual void clear_impl() = 0;
};

class TTrackBar : public TControl
{
private:
	bool m_redraw;

public:
	TTrackBar(TEventWindow* parent, DWORD style);
	void redraw(bool yes) { m_redraw = yes; }
	bool redraw() const { return m_redraw; }
	void selection(int lMin, int lMax);
	void sel_start(int lStart);
	int  sel_start() const; // returns starting pos of current selection
	int  sel_end() const; // returns end pos
	void sel_clear();
	int  pos();
	void pos(int lPos);
	void range(int lMin, int lMax);
};
