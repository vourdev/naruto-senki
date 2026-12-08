#pragma once
#include "Defines.h"

class CreditsLayer : public Layer
{
public:
	bool init() override;

	CREATE_FUNC(CreditsLayer);

private:
	Node *_scrollNode = nullptr;
	float _scrollStartY = 0.0f;
	float _scrollEndY = 0.0f;
	float _scrollDuration = 0.0f;
	bool _isExiting = false;

	void onEnterTransitionDidFinish() override;
	void startScrolling();
	void restartCredits();

	void onReturnBtn(Ref *sender);
	void keyBackClicked() override;
};
