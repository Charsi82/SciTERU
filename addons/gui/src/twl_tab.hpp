#pragma once

class TTabControl : public TNotifyWin, public THasIconWin
{
	int m_last_selected_idx{};
	std::vector<TWin*> panels;

public:
	TTabControl(TEventWindow* form);
	~TTabControl();
	void add_tab(wchar_t* caption, TWin* data, int image_idx = -1);
	void remove_tab(int idx = -1);
	TWin* get_data(int idx = -1);
	void selected(int idx);
	int selected();
	int fixedwidth();
	void fixedwidth(int flag);
	void tab_style(LONG_PTR flag, bool set = true);
	void set_item_size(int w, int h);
	int getRowCount() const;
	void getRect(Rect&) const;
	int handle_notify(void* p) override;

private:
	void destroy_panels();
	void set_image_list(bool bSmallIcon, HIMAGELIST hImageList) override;
	virtual void handle_select(int id) = 0;
};
