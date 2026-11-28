#include "Core/Hero.hpp"
#include "HudLayer.h"
#include "UI/NswosOptions.hpp"

void HPBar::registerNswosFrames()
{
	// already registered when the level plate has the NSWOS size (BlackSoul's is 58 px wide)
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

	// NSWOS art node: plate + bar in art pixels, drawn at kHpBarArtScale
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
		CharacterBase *currentSlayer;

		if (_delegate->isFlog())
		{
			if (_slayer->getSecMaster() &&
				_slayer->getName() != SkillEnum::KageHand &&
				_slayer->getName() != SkillEnum::KageHands)
			{
				if (_slayer->getSecMaster()->getController())
					currentSlayer = _slayer->getSecMaster()->getController();
				else
					currentSlayer = _slayer->getSecMaster();
			}
			else if (_slayer->getMaster())
			{
				if (_slayer->getMaster()->getController())
					currentSlayer = _slayer->getMaster()->getController();
				else
					currentSlayer = _slayer->getMaster();
			}
			else
			{
				if (_slayer->getController())
					currentSlayer = _slayer->getController();
				else
					currentSlayer = _slayer;
			}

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
			if (_delegate->getMaxHP() == 10000)
				currentSlayer->addCoin(30);
			else if (_delegate->getMaxHP() == 5000)
				currentSlayer->addCoin(20);
			else
				currentSlayer->addCoin(10);
		}
		else if (_delegate->isTower())
		{
			if (_slayer->getSecMaster() &&
				_slayer->getName() != SkillEnum::KageHand &&
				_slayer->getName() != SkillEnum::KageHands &&
				_slayer->getName() != SummonEnum::SmallSlug)
			{
				if (_slayer->getSecMaster()->getController())
					currentSlayer = _slayer->getSecMaster()->getController();
				else
					currentSlayer = _slayer->getSecMaster();
			}
			else if (_slayer->getMaster())
			{
				if (_slayer->getMaster()->getController())
					currentSlayer = _slayer->getMaster()->getController();
				else
					currentSlayer = _slayer->getMaster();
			}
			else
			{
				if (_slayer->getController())
					currentSlayer = _slayer->getController();
				else
					currentSlayer = _slayer;
			}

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
			if (_delegate->getName() == HeroEnum::Kakuzu && getGameLayer()->_isOugis2Game)
			{
				bool reieveAble = false;
				if (_delegate->getCKR2() >= 25000 && _delegate->hearts > 0)
				{
					if (_delegate->isPlayer())
						reieveAble = true;
					else if (_delegate->isCom())
						reieveAble = true;
				}

				if (reieveAble && _delegate->getState() != State::O2ATTACK && !_delegate->_isInvincible && _delegate->getState() != State::DEAD)
				{
					if (_delegate->_isSticking)
						_delegate->_isSticking = false;

					if (_delegate->getState() == State::FLOAT ||
						_delegate->getState() == State::AIRHURT)
					{
						setPositionY(_delegate->_originY);
						_delegate->_originY = 0;
						getGameLayer()->reorderChild(_delegate, -_delegate->getPositionY());
					}

					if (_delegate->isPlayer())
					{
						getGameLayer()->getHudLayer()->skill5Button->unLock();
						_delegate->setState(State::IDLE);
						getGameLayer()->setSkillFinish(true);
						getGameLayer()->getHudLayer()->skill5Button->click();
						getGameLayer()->getHudLayer()->skill5Button->setLock();
					}
					else
					{
						if (_delegate->_isCanOugis2)
						{
							_delegate->setState(State::IDLE);
							_delegate->attack(OUGIS2);
						}
					}
					_delegate->hearts -= 1;

					if (_delegate->_heartEffect)
					{
						auto frame = getSpriteFrame("Heart_Effect_{:02d}", _delegate->hearts);
						_delegate->_heartEffect->setDisplayFrame(frame);
					}

					if (_delegate->hearts < 1)
					{
						if (_delegate->isPlayer())
							getGameLayer()->getHudLayer()->skill4Button->setLock();
					}

					return;
				}

				if (_delegate->getState() == State::O2ATTACK)
				{
					return;
				}
			}

			if (_delegate->_isControlled)
			{
				_delegate->_isSuicide = true;
				currentSlayer = _delegate->getController();
			}
			else if (_slayer->getSecMaster() &&
					 _slayer->getName() != SkillEnum::KageHand &&
					 _slayer->getName() != SkillEnum::KageHands &&
					 _slayer->getName() != SummonEnum::SmallSlug &&
					 _slayer->getName() != SkillEnum::FakeItachi)
			{
				if (_slayer->getSecMaster()->getController())
					currentSlayer = _slayer->getSecMaster()->getController();
				else
					currentSlayer = _slayer->getSecMaster();
			}
			else if (_slayer->getMaster())
			{
				if (_slayer->getMaster()->getController())
					currentSlayer = _slayer->getMaster()->getController();
				else
					currentSlayer = _slayer->getMaster();
			}
			else
			{
				if (_slayer->getController())
					currentSlayer = _slayer->getController();
				else
					currentSlayer = _slayer;
			}

			if (currentSlayer->getName() == HeroEnum::Kakuzu)
			{
				if (currentSlayer->hearts <= 4)
				{
					currentSlayer->hearts += 1;

					if (currentSlayer->_heartEffect)
					{
						auto frame = getSpriteFrame("Heart_Effect_{:02d}", currentSlayer->hearts);
						currentSlayer->_heartEffect->setDisplayFrame(frame);
					}

					if (currentSlayer->isPlayer())
					{
						if (currentSlayer->getMonsterArray().size() < 3 && currentSlayer->getLV() >= 2)
						{
							getGameLayer()->getHudLayer()->skill4Button->unLock();
						}
					}
				}
			}

			if (currentSlayer->isNotFlog())
			{
				uint32_t realKillNum = currentSlayer->getKillNum() + 1;
				currentSlayer->setKillNum(realKillNum);

				int multiKill = 0;
				int killStreak = 0;
				if (_delegate->isPlayerOrCom() && _delegate->isNotGuardian() &&
					currentSlayer->isPlayerOrCom() && currentSlayer->isNotGuardian())
				{
					struct cc_timeval now;
					CCTime::gettimeofdayCocos2d(&now, nullptr);
					const double nowSec = now.tv_sec + now.tv_usec / 1000000.0;
					if ((nowSec - currentSlayer->_lastKillTimeSec) <= 14.0)
						currentSlayer->_multiKillCount++;
					else
						currentSlayer->_multiKillCount = 1;
					currentSlayer->_lastKillTimeSec = nowSec;
					currentSlayer->_killStreak++;
					multiKill = static_cast<int>(currentSlayer->_multiKillCount);
					killStreak = static_cast<int>(currentSlayer->_killStreak);
				}

				getGameLayer()->setReport(currentSlayer->getName(), _delegate->getName(),
										  currentSlayer->getKillNum(), multiKill, killStreak);
				if (isOnlineHost)
					getGameLayer()->notifyOnlineKillReport(currentSlayer, _delegate, multiKill, killStreak);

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
			}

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
