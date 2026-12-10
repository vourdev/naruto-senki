#pragma once
#include "LoadLayer.h"

class SelectLayer : public Layer
{
public:
	~SelectLayer();

	const char *_selectHero = nullptr;
	const char *_playerSelect = nullptr;
	const char *_com1Select = nullptr;
	const char *_com2Select = nullptr;
	const char *_com3Select = nullptr;
	CCArray *_selectList = nullptr;

	static inline const char *normalizeSelectArg(const char *var)
	{
		return (var && var[0] != '\0') ? var : nullptr;
	}

	void setSelectHero(const char *var) { _playerSelect = normalizeSelectArg(var); }
	void setCom1Select(const char *var) { _com1Select = normalizeSelectArg(var); }
	void setCom2Select(const char *var) { _com2Select = normalizeSelectArg(var); }
	void setCom3Select(const char *var) { _com3Select = normalizeSelectArg(var); }
	void setSelectList(CCArray *var) { _selectList = var; }
	void setSelectMap(int id);
	int getSelectMap() const { return _selectedMapId; }

	void onGameStart();
	void backToModeSelect();
	void setPlayerSelected(const char *charName) {}

	CREATE_FUNC(SelectLayer);

private:
	void onExitTransitionDidStart() override;
	void onEnterTransitionDidFinish() override;
	void keyBackClicked() override;

	bool isStart = false;
	int _selectedMapId = 0;
};
