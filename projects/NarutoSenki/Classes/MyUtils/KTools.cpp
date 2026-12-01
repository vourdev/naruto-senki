#include "KTools.h"
#include "MyUtils/CMD5Checksum.h"
#include "Utils/Cocos2dxHelper.hpp"
#include "UI/NswosTheme.hpp"
#include <unordered_map>
#include <unordered_set>
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
#include "../../../cocos2dx/platform/android/jni/JniHelper.h"
#endif

bool KTools::readXMLToArray(const string &filePath, CCArray *&array)
{
	static std::unordered_map<std::string, CCArray *> s_xmlCache;
	if (auto it = s_xmlCache.find(filePath); it != s_xmlCache.end())
	{
		if (array)
			array->addObjectsFromArray(it->second);
		return true;
	}

	unsigned long nSize;
	auto data = (const char *)FileUtils::sharedFileUtils()->getFileData(filePath.c_str(), "r", &nSize);
	if (data == nullptr)
	{
		Diagnostics::logXmlError(filePath.c_str(), 0, "File is null or cannot be read");
		CCMessageBox(format("Data {} is null", filePath).c_str(), "Read XML Error");
		return false;
	}
	tinyxml2::XMLDocument doc;
	auto err = doc.Parse(data, nSize);
	delete[] data;
	if (err)
	{
		Diagnostics::logXmlError(filePath.c_str(), doc.ErrorLineNum(), tinyxml2::XMLDocument::ErrorIDToName(err));
		CCMessageBox(format("XML Error in {}: {} (line {})", filePath, tinyxml2::XMLDocument::ErrorIDToName(err), doc.ErrorLineNum()).c_str(), "Parse XML Error");
		return false;
	}

	auto rootEle = doc.RootElement();
	auto actionEle = rootEle->FirstChildElement();

	while (actionEle)
	{
		// const char *actionName = actionEle->FirstAttribute()->Value();
		// CCLog("[%s]",actionName);

		auto actionNodeEle = actionEle->FirstChildElement();
		auto actionArray = CCArray::create();
		auto actionData = CCArray::create();
		auto actionFrame = CCArray::create();
		while (actionNodeEle)
		{
			// CCLog("+[%s]",actionNodeEle->Name());
			if (!is_same(actionNodeEle->Name(), "frame"))
			{
				auto dataEle = actionNodeEle->FirstChildElement();

				while (dataEle)
				{
					if (!dataEle->FirstAttribute())
					{
						// <p>/<e> without attribute would deref NULL; skip it
						Diagnostics::logXmlError(filePath.c_str(), dataEle->GetLineNum(), "data element without attribute skipped");
						dataEle = dataEle->NextSiblingElement();
						continue;
					}
					const char *nodeKey = dataEle->FirstAttribute()->Value();
					const char *rawText = dataEle->GetText();
					CCString *nodeValue = CCString::create(rawText ? rawText : "");

					// CCLog("%s:%s",nodeKey,nodeValue->getCString());
					auto dataDic = CCDictionary::create();
					dataDic->setObject(nodeValue, nodeKey);

					actionData->addObject(dataDic);
					dataEle = dataEle->NextSiblingElement();
				}
			}
			else
			{
				auto frameEle = actionNodeEle->FirstChildElement();

				while (frameEle)
				{
					const char *nodeKey;
					if (is_same(frameEle->Name(), "f"))
						nodeKey = frameEle->Name();
					else if (frameEle->FirstAttribute())
						nodeKey = frameEle->FirstAttribute()->Value();
					else
					{
						// event element without type attribute would deref NULL; skip it
						Diagnostics::logXmlError(filePath.c_str(), frameEle->GetLineNum(), "frame event without attribute skipped");
						frameEle = frameEle->NextSiblingElement();
						continue;
					}

					const char *rawText = frameEle->GetText();
					CCString *nodeValue = CCString::create(rawText ? rawText : "");

					// CCLog("%s:%s",nodeKey,nodeValue->getCString());
					auto frameDic = CCDictionary::create();
					frameDic->setObject(nodeValue, nodeKey);
					actionFrame->addObject(frameDic);

					frameEle = frameEle->NextSiblingElement();
				}
			}
			actionNodeEle = actionNodeEle->NextSiblingElement();
		}
		actionArray->addObject(actionData);
		actionArray->addObject(actionFrame);

		array->addObject(actionArray);
		actionEle = actionEle->NextSiblingElement();
	}

	if (array)
	{
		auto *cached = CCArray::createWithArray(array);
		if (cached)
		{
			cached->retain();
			s_xmlCache.emplace(filePath, cached);
		}
	}

	return true;
}

int isExisted(void *para, int n_column, char **column_value, char **column_name)
{
	bool *isExisted_ = (bool *)para;
	*isExisted_ = (**column_value) != '0';
	return 0;
}

void KTools::encode(string &str, int radomKey)
{
	for (size_t i = 0; i < str.length(); i++)
	{
		int ch = str[i];
		ch += radomKey;
		str[i] = ch;
	}
	str += radomKey;
}

void KTools::decode(string &str)
{
	size_t num = str.length() - 1;
	int key = str[num];
	str = str.substr(0, num);

	for (size_t i = 0; i < str.length(); i++)
	{
		int ch = str[i];
		ch -= key;
		str[i] = ch;
	}
}

void KTools::initTableInDB()
{
	sqlite3 *pDB = nullptr;
	char *errorMsg = nullptr;
	string path = FileUtils::sharedFileUtils()->getWritablePath() + "sql.db";
	int result = sqlite3_open(path.c_str(), &pDB);
	if (result != SQLITE_OK)
	{
		CCLOG("open sql file Failed!");
		return;
	}

	string sql = "drop table IF EXISTS Achievement";

	sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

	sql = "create table if not exists CharRecord (name char(20)  primary key ,column1 char(10),column2 char(10),column3 char(10))";
	sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);
	// errorMsg is checked below to detect a missing GameRecord table, so
	// clear anything left by the statements above (and free it).
	sqlite3_free(errorMsg);
	errorMsg = nullptr;

	sql = "select * from  GameRecord";

	sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

	if (errorMsg != nullptr)
	{
		sqlite3_free(errorMsg);
		errorMsg = nullptr;
		sql = "create table if not exists GameRecord (id char(10) primary key,coin char(20),version char(20))";
		sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

		auto coin = "n>";
		sql = format("insert into GameRecord values(1,'{}','1')", coin);
		int result = sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

		if (errorMsg != nullptr)
		{
			CCLOG("exec sql %s failed with mgs: %s", sql.c_str(), errorMsg);
			sqlite3_close(pDB);
			return;
		}
	}

	std::unordered_set<string> existingHeroes;
	char **namesResult = nullptr;
	int row = 0;
	int col = 0;
	if (sqlite3_get_table(pDB, "select name from CharRecord", &namesResult, &row, &col, &errorMsg) == SQLITE_OK && namesResult)
	{
		for (int r = 1; r <= row; ++r)
		{
			if (namesResult[r] && namesResult[r][0] != '\0') // decode() needs a non-empty string
			{
				string decoded = namesResult[r];
				decode(decoded);
				existingHeroes.insert(decoded);
			}
		}
		sqlite3_free_table(namesResult);
	}
	if (errorMsg)
	{
		sqlite3_free(errorMsg);
		errorMsg = nullptr;
	}

	for (size_t i = 0; i < kHeroNum; i++)
	{
		if (existingHeroes.count(kHeroList[i]))
			continue;

		string name = kHeroList[i];
		int key = rand() % 50 + 40;
		encode(name, key);

		string column1DB = "0";
		key = rand() % 60 + 40;
		encode(column1DB, key);

		string column2DB = "0";
		key = rand() % 60 + 40;
		encode(column2DB, key);

		string column3DB = "";
		key = rand() % 60 + 40;
		encode(column3DB, key);

		sql = format("insert or ignore into CharRecord values('{}','{}','{}','{}')", name, column1DB, column2DB, column3DB);
		sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

		if (errorMsg != nullptr)
		{
			CCLOG("exec sql %s failed with mgs: %s", sql.c_str(), errorMsg);
			sqlite3_free(errorMsg);
			sqlite3_close(pDB);
			return;
		}
	}

	sqlite3_close(pDB);
}

void KTools::initColumeInDB()
{
	sqlite3 *pDB = nullptr;
	char *errorMsg = nullptr;
	string path = FileUtils::sharedFileUtils()->getWritablePath() + "sql.db";
	int result = sqlite3_open(path.c_str(), &pDB);
	if (result != SQLITE_OK)
	{
		CCLOG("open sql file Failed!");
		return;
	}

	char **result2 = nullptr;
	int row = 0;
	int column = 0;

	string sql = "select coin from GameRecord";
	if (sqlite3_get_table(pDB, sql.c_str(), &result2, &row, &column, nullptr) == SQLITE_OK && result2 && row > 0)
	{
		string str2 = result2[1] ? result2[1] : "";
		if (!str2.empty())
			decode(str2);

		string str3 = "uuuuu<";
		decode(str3);
		if (to_int(str2.c_str()) > to_int(str3.c_str()))
		{
			auto coin = "uuuuu<";
			sql = format("update GameRecord set coin='{}'", coin);
			sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);
			if (errorMsg)
			{
				sqlite3_free(errorMsg);
				errorMsg = nullptr;
			}
		}
	}
	if (result2)
		sqlite3_free_table(result2);
	sqlite3_close(pDB);
}

void KTools::prepareFileOGG(const string & /*listName*/, bool /*unload*/)
{
	// Sound preloading was removed; effects always lazy-load on demand.
}

sqlite3 *KTools::prepareTableInDB()
{
	sqlite3 *pDB = nullptr;

	string path = FileUtils::sharedFileUtils()->getWritablePath() + "sql.db";
	int result = sqlite3_open(path.c_str(), &pDB);

	if (result != SQLITE_OK)
	{
		CCMessageBox(path.c_str(), "open sql file Failed!");
		return nullptr;
	}

	return pDB;
}

bool KTools::saveToSQLite(const char *table /* ="GameRecord"*/, const char *column /* =nullptr */, const char *value /* =nullptr */, bool isBuy /*= false */)
{
	sqlite3 *pDB = prepareTableInDB();
	char *errorMsg = nullptr;
	if (pDB != nullptr)
	{
		int key = rand() % 60 + 40;
		string coin = value;
		encode(coin, key);

		string sql = format("update {} set {}='{}'", table, column, coin);
		sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

		if (errorMsg != nullptr)
		{
			sqlite3_free(errorMsg);
			sqlite3_close(pDB);
			return false;
		}

		sqlite3_close(pDB);
		return true;
	}

	return false;
}

string KTools::readFromSQLite(const char *table /* ="GameRecord" */, const char *column /* =nullptr */, const char *value /* =nullptr */)
{
	sqlite3 *pDB = prepareTableInDB();

	if (pDB != nullptr)
	{
		char **result;

		string sql = format("select {} from  GameRecord", "coin");
		int row = 0;
		int column = 0;

		sqlite3_get_table(pDB, sql.c_str(), &result, &row, &column, nullptr);

		string str = result[1];
		decode(str);
		sqlite3_free_table(result);
		sqlite3_close(pDB);
		return str;
	}
	sqlite3_close(pDB);
	return "";
}

string KTools::readSQLite(const char *table, const char *column, const char *value, const char *targetColumn)
{
	sqlite3 *pDB = prepareTableInDB();

	if (pDB != nullptr)
	{
		char **result;

		string sql = format("select {},{} from  {}", column, targetColumn, table);
		int row = 0;
		int column = 0;

		sqlite3_get_table(pDB, sql.c_str(), &result, &row, &column, nullptr);

		string target;
		for (int i = 0; i <= row * 2; i++)
		{
			string str = result[i];

			decode(str);
			if (str == value)
			{
				target = result[i + 1];
				decode(target);
				break;
			}
		}

		if (!is_same(targetColumn, "column3") &&
			!is_same(targetColumn, "column4"))
		{
			target = std::to_string(to_int(target.c_str()));
		}

		sqlite3_free_table(result);
		sqlite3_close(pDB);
		return target;
	}
	sqlite3_close(pDB);
	return "";
}

void KTools::saveSQLite(const char *table, const char *relatedColumn, const char *value, const char *targetColumn, const string &targetValue, bool isPlus)
{
	char *errorMsg = nullptr;
	sqlite3 *pDB = prepareTableInDB();

	if (pDB != nullptr)
	{
		char **result;

		string sql = format("select {},{} from {}", relatedColumn, targetColumn, table);
		int row = 0;
		int column = 0;

		sqlite3_get_table(pDB, sql.c_str(), &result, &row, &column, nullptr);

		string target;
		string columnValue;
		for (int i = 0; i <= row * 2; i++)
		{
			string str = result[i];
			decode(str);
			if (str == value)
			{
				columnValue = result[i];
				target = result[i + 1];
				decode(target);
				break;
			}
		}

		string saveValue;
		if (isPlus)
		{
			saveValue = targetValue + target;
			sql = format(("update {} set {}='{}' where {}='{}'"), table, targetColumn, saveValue, relatedColumn, columnValue);
		}
		else
		{
			saveValue = targetValue;
		}
		int key = rand() % 50 + 40;
		encode(saveValue, key);
		sql = format("update {} set {}='{}' where {}='{}'", table, targetColumn, saveValue, relatedColumn, columnValue);
		sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, nullptr);

		if (isPlus)
		{
			char **result2 = nullptr;
			sql = "select coin from GameRecord";
			if (sqlite3_get_table(pDB, sql.c_str(), &result2, &row, &column, nullptr) == SQLITE_OK && result2 && row > 0)
			{
				string str2 = result2[1] ? result2[1] : "";
				if (!str2.empty())
					decode(str2);

				string str3 = "uuuuu<";
				decode(str3);

				if (to_int(str2.c_str()) > to_int(str3.c_str()))
				{
					auto coin = "uuuuu<";
					sql = format("update GameRecord set coin='{}'", coin);
					sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);
					if (errorMsg)
					{
						sqlite3_free(errorMsg);
						errorMsg = nullptr;
					}
				}
			}
			if (result2)
				sqlite3_free_table(result2);
		}

		sqlite3_free_table(result);
		sqlite3_close(pDB);
		return;
	}
	sqlite3_close(pDB);
}

int KTools::readWinNumFromSQL(const char *heroName)
{
	string winNum = readSQLite("CharRecord", "name", heroName, "column1");
	return to_int(winNum.c_str());
}

int KTools::readCoinFromSQL()
{
	auto coins = readFromSQLite();
	return to_int(coins.c_str());
}

const char *KTools::readRecordTimeFromSQL(const char *heroName)
{
	// The returned pointer must outlive this call (the temporary string did not).
	static string recordTime;
	recordTime = readSQLite("CharRecord", "name", heroName, "column3");
	return recordTime.c_str();
}

string KTools::encodeData(string data)
{
	// SHA1 *sha1;
	// unsigned char *digest;
	string dataMD5 = CMD5Checksum::GetMD5OfString(data);

	// sha1=new SHA1;
	////sha1->addBytes( "goldlion" ,strlen( "goldlion" ));//
	// string result=(char*) digest;
	// delete sha1;
	// free(digest);
	return dataMD5;
}

bool CCTips::init(const char *tips)
{
	RETURN_FALSE_IF(!Sprite::init());

	setAnchorPoint(Vec2(0.5, 0.5));
	setCascadeOpacityEnabled(true);
	auto strings = CCDictionary::createWithContentsOfFile("Config/strings.xml");
	const char *reply = ((CCString *)strings->objectForKey(tips))->m_sString.c_str();

	auto tipLabel = CCLabelBMFont::create(reply, nswos::kFont);
	const float txtScale = 0.26f * nswos::K;
	tipLabel->setScale(txtScale);
	tipLabel->setColor(nswos::kColorWarmGold);

	const float padX = 14.0f;
	const float w = MAX(120.0f, tipLabel->getContentSize().width * txtScale + padX * 2.0f);
	const float h = 20.0f;
	auto bg = LayerColor::create(ccc4(18, 18, 24, 232), w, h);
	bg->ignoreAnchorPointForPosition(false);
	bg->setAnchorPoint(Vec2(0.5f, 0.5f));
	bg->setPosition(Vec2(0, 0));
	auto rim = nswos::kColorGoldRim;
	auto topLine = LayerColor::create(rim, w, 1.0f); topLine->setPosition(Vec2(0, h - 1.0f)); bg->addChild(topLine, 1);
	auto botLine = LayerColor::create(rim, w, 1.0f); botLine->setPosition(Vec2(0, 0)); bg->addChild(botLine, 1);
	addChild(bg, 4999);

	tipLabel->setPosition(Vec2(0, 0));
	addChild(tipLabel, 5000);
	setPosition(Vec2(winSize.width / 2, 50));
	auto call = CallFunc::create(std::bind(&CCTips::onDestroy, this));

	auto mv = MoveBy::create(0.2f, Vec2(0, 12));
	auto fadeOut = FadeOut::create(0.2f);
	auto delay = DelayTime::create(2.0f);
	auto sp = Spawn::create(fadeOut, mv, nullptr);
	auto seq = newSequence(sp, delay, call);
	runAction(seq);

	return true;
}

void CCTips::onDestroy()
{
	removeAllChildren();
	removeFromParent();
}

CCTips *CCTips::create(const char *tips)
{
	CCTips *ab = new CCTips();
	if (ab && ab->init(tips))
	{
		ab->autorelease();
		return ab;
	}
	else
	{
		delete ab;
		return nullptr;
	}
}
