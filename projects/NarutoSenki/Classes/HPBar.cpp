#include "Core/Hero.hpp"
#include "HudLayer.h"
#include "UI/NswosOptions.hpp"
#include "Data/Bounty.hpp"

namespace
{
CharacterBase *resolveKillCredit(CharacterBase *slayer)
{
	if (!slayer)
		return nullptr;

	CharacterBase *cur = slayer;
	for (int depth = 0; depth < 8 && cur; ++depth)
	{
		// A unit that already ran dealloc() is no longer valid kill credit.
		if (cur->getState() == State::DEAD && !cur->getParent())
			return nullptr;
		const std::string &name = cur->getName();
		const bool skipSecMaster = (name == SkillEnum::KageHand ||
									name == SkillEnum::KageHands ||
									name == SkillEnum::FakeItachi);
		CharacterBase *next = nullptr;
		if (!skipSecMaster && cur->getSecMaster() && cur->getSecMaster() != cur)
			next = cur->getSecMaster();
		else if (cur->getMaster() && cur->getMaster() != cur)
			next = cur->getMaster();

		if (next)
		{
			cur = next;
			continue;
		}
		break;
	}
	if (cur && cur->getController())
		cur = cur->getController();
	return cur;
}
} // namespace

void HPBar::registerNswosFrames()
{
	// already registered when the level plate has the new art size (Kenshin's is 58 px wide)
	auto current = SpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName("hp_bottom1.png");
	if (current && current->getOriginalSize().width > 200)
		return;
	static const char *const kNames[] = {
		"hp_bottom", "hp_bottom1", "hp_bottom2", "hp_bottom3", "hp_bottom4", "hp_bottom5", "hp_bottom6",
		"hp_bar", "hp_bar_b", "hp_bar_r", "flog_bar_buttom", "flog_bar", "flog_bar_r"};
	auto cache = SpriteFrameCache::sharedSpriteFrameCache();
	for (auto name : kNames)
	{
		auto tex = TextureCache::sharedTextureCache()->addImage(format("UI/NSWOS/hpbar/{}.png", name).c_str());
		if (!tex)
			continue;
		const auto size = tex->getContentSize();
		cache->addSpriteFrame(SpriteFrame::createWithTexture(tex, CCRect(0, 0, size.width, size.height)),
							  format("{}.png", name).c_str());
	}
}

bool HPBar::init(const char *szImage)
{
	RETURN_FALSE_IF(!Sprite::init());
	registerNswosFrames();

	char fileName[3] = "xx";
	strncpy(fileName, szImage, 2);
	_isFlogBar = !is_same(fileName, "hp");

	// Art node: plate + bar in art pixels, drawn at kHpBarArtScale
	_art = Node::create();
	_art->setScale(kHpBarArtScale);
	addChild(_art);

	hpBar = Sprite::createWithSpriteFrameName(szImage);
	hpBar->setAnchorPoint(Vec2(0, 0));
	_art->addChild(hpBar, 1);

	hpBottom = Sprite::createWithSpriteFrameName(_isFlogBar ? "flog_bar_buttom.png" : "hp_bottom.png");
	hpBottom->setAnchorPoint(Vec2(0, 0));
	_art->addChild(hpBottom, -1);
	syncBar();

	return true;
}

void HPBar::syncBar()
{
	if (_isFlogBar)
		hpBar->setPosition(Vec2(4, 4));
	else // level plates (290 px) start the trough after the circle, the plain plate (215 px) at once
		hpBar->setPosition(Vec2(hpBottom->getContentSize().width > 250 ? 79 : 4, 23));
}

void HPBar::setBottomFrame(SpriteFrame *frame)
{
	if (!frame)
		return;
	hpBottom->setDisplayFrame(frame);
	syncBar();
}

float HPBar::getDisplayWidth() const
{
	return hpBottom->getContentSize().width * kHpBarArtScale;
}

void HPBar::changeBar(const char *szImage)
{
	auto frame = getSpriteFrame(szImage);
	hpBar->setDisplayFrame(frame);
}

void HPBar::loseHP(float percent)
{
	const bool isOnline = getGameLayer() && getGameLayer()->isOnlineGame();
	const bool isOnlineHost = isOnline && getGameLayer()->isOnlineHost();
	if (isOnline && !isOnlineHost)
	{
		const float clamped = percent < 0.0f ? 0.0f : (percent > 1.0f ? 1.0f : percent);
		hpBar->runAction(ScaleTo::create(0.15f, clamped, 1));
		if (_delegate && _delegate->isPlayer() && getGameLayer())
			getGameLayer()->setHPLose(clamped);
		return;
	}

	if (auto layer = getGameLayer())
	{
		const bool isCenterTower = (_delegate->getName() == TowerEnum::KonohaCenter ||
									_delegate->getName() == TowerEnum::AkatsukiCenter);
		if (isCenterTower)
		{
			const Group towerGroup = _delegate->getGroup();
			const bool isEnemySide = (towerGroup != layer->playerGroup);
			bool guardianEnabled = false;
			if (isOnlineHost)
			{
				guardianEnabled = layer->isOnlineGuardianEnabled(towerGroup);
			}
			else
			{
				guardianEnabled = isEnemySide
									  ? nswos::options::isEnemyGuardianEnabled()
									  : nswos::options::isTeamGuardianEnabled();
			}
			if (guardianEnabled && !layer->hasSpawnedGuardian(towerGroup) && percent <= 0.8f)
			{
				layer->initGard(towerGroup);
			}
		}

		if (layer->hasSpawnedGuardian(Group::Konoha) || layer->hasSpawnedGuardian(Group::Akatsuki))
		{
			const bool centerHasGuardian = isCenterTower && layer->hasSpawnedGuardian(_delegate->getGroup());
			if (auto _slayer = _delegate->_slayer)
			{
				_slayer->isHurtingTower = centerHasGuardian;
			}
		}
	}

	if (percent <= 0)
	{
		CharacterBase *_slayer = _delegate->_slayer;
		CharacterBase *currentSlayer = resolveKillCredit(_slayer);
		// Never dereference a null slayer, even for a controlled unit.
		if (!currentSlayer)
			return;

		if (_delegate->isFlog())
		{

			if (currentSlayer->getLV() != 6)
			{
				if (currentSlayer->getName() == HeroEnum::Naruto ||
					currentSlayer->getName() == HeroEnum::SageNaruto)
				{
					currentSlayer->setEXP(currentSlayer->getEXP() + 12);
					currentSlayer->changeHPbar();
				}
				else
				{
					currentSlayer->setEXP(currentSlayer->getEXP() + 10);
					currentSlayer->changeHPbar();
				}
			}

			if (currentSlayer->isPlayer())
			{
				if (_delegate->getMaxHP() == 10000)
				{
					_delegate->setCoinDisplay(30);
					getGameLayer()->setCoin("30");
					getGameLayer()->getHudLayer()->setEXPLose();
				}
				else if (_delegate->getMaxHP() == 5000)
				{
					_delegate->setCoinDisplay(20);
					getGameLayer()->setCoin("20");
					getGameLayer()->getHudLayer()->setEXPLose();
				}
				else
				{
					_delegate->setCoinDisplay(10);
					getGameLayer()->setCoin("10");
					getGameLayer()->getHudLayer()->setEXPLose();
				}
			}

			currentSlayer->_flogNum += 1;
			// Musou is the only single-screen mode with flogs: keep the skull counter live.
			if (GameLayer::isSingleScreenMode() && getGameLayer()->getHudLayer())
				getGameLayer()->getHudLayer()->updateMusouKills(currentSlayer->_flogNum);
			if (_delegate->getMaxHP() == 10000)
				currentSlayer->addCoin(30);
			else if (_delegate->getMaxHP() == 5000)
				currentSlayer->addCoin(20);
			else
				currentSlayer->addCoin(10);
		}
		else if (_delegate->isTower())
		{

			if ((currentSlayer->isNotFlog()))
			{
				getGameLayer()->setReport(currentSlayer->getName(), kRoleTower, currentSlayer->getKillNum());
				if (isOnlineHost)
					getGameLayer()->notifyOnlineTowerDestroyed(_delegate->getCharId(), currentSlayer->getName());

				if (currentSlayer->getLV() != 6)
				{
					if (currentSlayer->getName() == HeroEnum::Naruto ||
						currentSlayer->getName() == HeroEnum::SageNaruto)
					{
						currentSlayer->setEXP(currentSlayer->getEXP() + 625);
						currentSlayer->changeHPbar();
					}
					else
					{
						currentSlayer->setEXP(currentSlayer->getEXP() + 500);
						currentSlayer->changeHPbar();
					}
				}

				if (currentSlayer->isPlayer())
				{
					if (getGameLayer()->_isHardCoreGame)
					{
						if (_delegate->getMaxHP() > 40000)
						{
							getGameLayer()->setCoin("1000");
							_delegate->setCoinDisplay(1000);
						}
						else
						{
							getGameLayer()->setCoin("500");
							_delegate->setCoinDisplay(500);
						}
					}
					else
					{
						getGameLayer()->setCoin("300");
						_delegate->setCoinDisplay(300);
					}

					getGameLayer()->getHudLayer()->setEXPLose();
				}

				if (getGameLayer()->_isHardCoreGame)
				{
					if (_delegate->getMaxHP() > 40000)
						currentSlayer->addCoin(1000);
					else
						currentSlayer->addCoin(500);
				}
				else
				{
					currentSlayer->addCoin(300);
				}
			}

			for (auto otherSlayer : getGameLayer()->_CharacterArray)
			{
				if (currentSlayer->getGroup() == otherSlayer->getGroup() &&
					currentSlayer->getName() != otherSlayer->getName())
				{
					if (otherSlayer->getLV() != 6)
					{
						otherSlayer->setEXP(otherSlayer->getEXP() + 250);
						otherSlayer->changeHPbar();
					}

					if (otherSlayer->isPlayer())
					{
						if (getGameLayer()->_isHardCoreGame)
						{
							if (_delegate->getMaxHP() > 40000)
							{
								getGameLayer()->setCoin("850");
								_delegate->setCoinDisplay(850);
							}
							else
							{
								getGameLayer()->setCoin("350");
								_delegate->setCoinDisplay(350);
							}
						}
						else
						{
							getGameLayer()->setCoin("150");
							_delegate->setCoinDisplay(150);
						}

						getGameLayer()->getHudLayer()->setEXPLose();
					}

					if (getGameLayer()->_isHardCoreGame)
					{
						if (_delegate->getMaxHP() > 40000)
							otherSlayer->addCoin(850);
						else
							otherSlayer->addCoin(350);
					}
					else
					{
						otherSlayer->addCoin(150);
					}
				}
			}
		}
		else if (_delegate->isPlayerOrCom())
		{
			if (_delegate->_isControlled)
			{
				_delegate->_isSuicide = true;
				currentSlayer = _delegate->getController();
			}

			if (currentSlayer->isNotFlog())
			{
				uint32_t realKillNum = currentSlayer->getKillNum() + 1;
				currentSlayer->setKillNum(realKillNum);

				// Bounty: a rich enemy hero (streak or purse) pays every hero of the killer's team.
				const bool bountyKill = !_delegate->isGuardian() && currentSlayer->isPlayerOrCom() &&
										currentSlayer->isNotGuardian() &&
										currentSlayer->getGroup() != _delegate->getGroup();
				const uint32_t bounty =
					bountyKill ? computeBounty(_delegate->getStreak(), _delegate->getCoin()) : 0;

				getGameLayer()->setReport(currentSlayer->getName(), _delegate->getName(),
										  currentSlayer->getKillNum(), bounty);
				if (isOnlineHost)
					getGameLayer()->notifyOnlineKillReport(currentSlayer, _delegate, bounty);

				auto currentTeam = getGameLayer()->playerGroup;
				if (currentTeam == currentSlayer->getGroup())
				{
					int teamKills = to_int(getGameLayer()->getHudLayer()->KonoLabel->getString()) + 1;
					getGameLayer()->getHudLayer()->KonoLabel->setString(to_cstr(teamKills));
					getGameLayer()->getHudLayer()->updateKillScoreLayout();
				}
				else
				{
					int teamKills = to_int(getGameLayer()->getHudLayer()->AkaLabel->getString()) + 1;
					getGameLayer()->getHudLayer()->AkaLabel->setString(to_cstr(teamKills));
					getGameLayer()->getHudLayer()->updateKillScoreLayout();
				}

				if (currentSlayer->isNotGuardian())
				{
					uint32_t newTime = getGameLayer()->getTotalKills() + 1;
					getGameLayer()->setTotalKills(newTime);
				}

				if (currentSlayer->getLV() != 6)
				{
					if (currentSlayer->getName() == HeroEnum::Naruto ||
						currentSlayer->getName() == HeroEnum::SageNaruto)
					{
						currentSlayer->setEXP(currentSlayer->getEXP() + 125);
						currentSlayer->changeHPbar();
					}
					else
					{
						currentSlayer->setEXP(currentSlayer->getEXP() + 100);
						currentSlayer->changeHPbar();
					}
				}

				const bool isOpposingGuardianKill = _delegate->isGuardian() &&
													currentSlayer->getGroup() != _delegate->getGroup();
				if (currentSlayer->isPlayer())
				{
					if (isOpposingGuardianKill)
					{
						getGameLayer()->setCoin("1000");
						_delegate->setCoinDisplay(1000);
					}
					else if (!_delegate->isGuardian())
					{
						if (getGameLayer()->_isHardCoreGame)
						{
							getGameLayer()->setCoin(to_cstr(50 + (_delegate->getLV() - 1) * 10));
							_delegate->setCoinDisplay(50 + (_delegate->getLV() - 1) * 10);
						}
						else
						{
							getGameLayer()->setCoin(to_cstr(50));
							_delegate->setCoinDisplay(50);
						}
					}

					getGameLayer()->getHudLayer()->setEXPLose();
					const char *kl = getGameLayer()->getHudLayer()->killLabel->getString();
					int kills = to_int(kl) + 1;
					getGameLayer()->getHudLayer()->killLabel->setString(to_cstr(kills));
				}

				if (isOpposingGuardianKill)
				{
					currentSlayer->addCoin(1000);
				}
				else if (!_delegate->isGuardian())
				{
					if (getGameLayer()->_isHardCoreGame)
						currentSlayer->addCoin(50 + (_delegate->getLV() - 1) * 10);
					else
						currentSlayer->addCoin(50);
				}

				if (bountyKill)
				{
					currentSlayer->setStreak(currentSlayer->getStreak() + 1);
					if (bounty > 0)
					{
						for (auto ally : getGameLayer()->_CharacterArray)
						{
							if (!ally->isPlayerOrCom() || !ally->isNotGuardian() || ally->getGroup() != currentSlayer->getGroup())
								continue;
							ally->addCoin(bounty);
							if (ally->isPlayer())
							{
								getGameLayer()->setCoin(to_cstr(bounty));
								_delegate->setCoinDisplay(bounty);
							}
						}
					}
				}
			}

			_delegate->setStreak(0);

			for (auto otherSlayer : getGameLayer()->_CharacterArray)
			{
				if (currentSlayer->getGroup() == otherSlayer->getGroup() &&
					currentSlayer->getName() != otherSlayer->getName())
				{
					if (otherSlayer->getLV() != 6)
					{
						otherSlayer->setEXP(otherSlayer->getEXP() + 25);
						otherSlayer->changeHPbar();
					}

					const bool isOpposingGuardianAssist = _delegate->isGuardian() &&
														  otherSlayer->getGroup() != _delegate->getGroup();
					if (otherSlayer->isPlayer())
					{
						if (isOpposingGuardianAssist)
						{
							getGameLayer()->setCoin(to_cstr(850));
							_delegate->setCoinDisplay(850);
						}
						else if (!_delegate->isGuardian())
						{
							if (getGameLayer()->_isHardCoreGame)
							{
								getGameLayer()->setCoin(to_cstr(25 + (_delegate->getLV() - 1) * 10));
								_delegate->setCoinDisplay(25 + (_delegate->getLV() - 1) * 10);
							}
							else
							{
								getGameLayer()->setCoin(to_cstr(25));
								_delegate->setCoinDisplay(25);
							}
						}
						getGameLayer()->getHudLayer()->setEXPLose();
					}
					if (isOpposingGuardianAssist)
					{
						otherSlayer->addCoin(850);
					}
					else if (!_delegate->isGuardian())
					{
						if (getGameLayer()->_isHardCoreGame)
							otherSlayer->addCoin(25 + (_delegate->getLV() - 1) * 10);
						else
							otherSlayer->addCoin(25);
					}
				}
			}
		}

		_delegate->dead();
	}
	else
	{
		auto s = ScaleTo::create(0.2f, percent, 1);
		hpBar->runAction(s);

		if (_delegate->isPlayer())
			getGameLayer()->setHPLose(percent);
	}
}

HPBar *HPBar::create(const char *szImage)
{
	HPBar *hb = new HPBar();
	if (hb && hb->init(szImage))
	{
		hb->autorelease();
		return hb;
	}
	else
	{
		delete hb;
		return nullptr;
	}
}
