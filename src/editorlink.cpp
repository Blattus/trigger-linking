#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace ModState{
	bool isBinding = false;
}


class BindLineDrawer : public CCNode{
private:

    CCDrawNode* drawNode = nullptr;
    int targetGroup;
    NineSlice* preObjFrame = nullptr;
    CCSprite* preObj;
    CCArrayExt<CCObject*> curTargetObjects;
    GameObject* startObj;
	enum BindMode{
		EXISTING_GROUP,
		NEXT_FREE,
		DEFINED_TARGETID,
		NONE
	};
	enum BindMode bindMode;

public:
	enum FinishType{
		SPAWN,
		MOVE,
		ROTATE,
		SCALE,
		ADVANCED_FOLLOW
	};
	enum FinishType finishType;

    bool init(){
        if (!CCNode::init()) return false;

        auto editor = LevelEditorLayer::get();

		bindMode = NONE;

        preObjFrame = NineSlice::create("GJ_square05.png");
        preObjFrame->setVisible(false);
        preObjFrame->setOpacity(128);
        preObjFrame->setContentSize(CCSize(50.f,50.f));

        preObj = CCSprite::createWithSpriteFrameName("edit_eSpawnBtn_001.png");
        preObj->setPosition(preObjFrame->getContentSize()/2);
        preObjFrame->addChild(preObj,1001);

        this->addChild(preObjFrame,1000);

        drawNode = CCDrawNode::create();
        this->addChild(drawNode,999);
        this->scheduleUpdate();

		log::info("BindLineDrawer successfully initialized");

        return true;
    }



    void update(float dt){
		log::info("update!");

		auto editor = LevelEditorLayer::get();

		drawNode->clear();

		auto start = startObj->getPosition();
		auto end = editor->m_objectLayer->convertToNodeSpace(geode::cocos::getMousePos());

		float zoom = editor->m_objectLayer->getScale();

		auto lineCol = ccc4f(1,0,0,1);
		auto *target = editor->objectAtPosition(end);

		CCArrayExt<CCObject*> targets;
		if (target != nullptr) targets.push_back(target);

		bindMode = targetGroup == 0 ? NEXT_FREE : DEFINED_TARGETID;

		bool containsTarget = false;
		if (target != nullptr){
			for (auto *obj : curTargetObjects){
				if (obj == target){
					containsTarget = true;
					break;
				}
			}
			if (containsTarget) {
				if (Mod::get()->getSettingValue<bool>("linking-selectGroups") && targetGroup == 0 && target->m_groupCount > 0 && target->m_groups != nullptr) {
					bindMode = EXISTING_GROUP;
					
					int objGroup = target->m_groups->at(0);
					CCArrayExt<CCObject*> selectedGroupObj;

					for (auto obj : CCArrayExt(editor->getAllObjects())){
						auto *gameObj = typeinfo_cast<GameObject*>(obj);
						if (gameObj == nullptr) continue;
						for (int i=0; i<gameObj->m_groupCount; i++){
							if (gameObj->m_groups->at(i) == objGroup){
								selectedGroupObj.push_back(obj);
							}
						}
					};
					targets = selectedGroupObj;

					for (auto obj : CCArrayExt(selectedGroupObj)){
						typeinfo_cast<GameObject*>(obj)->selectObject(ccc3(0,255,255));
					};

				}
				else {
					target->selectObject(ccc3(0,255,255));
				}
			}
		}

		if(!curTargetObjects.empty() && !containsTarget){
			for (auto *obj : curTargetObjects){
				typeinfo_cast<GameObject*>(obj)->deselectObject();
			};
		}

		//visuals...

		if ((target == nullptr && !curTargetObjects.empty()) || (target != nullptr && curTargetObjects.empty())){
			if (target != nullptr){
				preObjFrame->stopAllActions();
				preObj->stopAllActions();

				preObjFrame->setVisible(true);
				preObj->setVisible(true);
				preObjFrame->setScale(0.5f);
				preObj->setScale(0.5f);
				preObjFrame->runAction(CCFadeIn::create(0.2f));
				preObj->runAction(CCFadeIn::create(0.2f));
				preObjFrame->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.4f, 1.f)));
				preObj->runAction(CCEaseBackOut::create(CCScaleTo::create(0.6f, 1.f)));
			}
			else{
				preObjFrame->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.4f, 0.5f)));
				preObj->runAction(CCEaseBackIn::create(CCScaleTo::create(0.4f, 0.2f)));
				preObjFrame->runAction(CCSequence::create(
					CCFadeOut::create(0.2f),
					CCHide::create(),
					nullptr
				));
				preObj->runAction(CCSequence::create(
				CCFadeOut::create(0.2f),
				CCHide::create(),
				nullptr
				));

			}

		}

		//main logic
		if (target != nullptr){
			lineCol = ccc4f(0,1,0,1);

			auto *targetSpr = target->displayFrame();
			if (targetSpr != nullptr){
				preObj->setDisplayFrame(targetSpr);
				preObjFrame->setContentSize(preObj->getContentSize()+CCSize(12,12)); //CCSize at the end is padding!
				preObj->setPosition(preObjFrame->getContentSize()/2);
			}
		}

		preObjFrame->setPosition(end.x,end.y+preObjFrame->getContentHeight()/2+5);

		curTargetObjects = targets;

		drawNode->drawSegment(start, end, 1.5f/zoom, ccc4f(0,0,0,1));
		drawNode->drawDot(start, 3.f/zoom, ccc4f(0,0,0,1));

		drawNode->drawSegment(start, end, 0.5f/zoom, lineCol);
		drawNode->drawDot(start, 1.f/zoom, lineCol);
    }

	void finish(){
		if (finishType == SPAWN){
			finishSpawn();
		}
	}

    bool finishSpawn(){
		log::info("BindLineDrawer finish functionn called");
		auto *editor = LevelEditorLayer::get();
		if (curTargetObjects.empty()){ // cancelled
			log::info("Connection cancelled");
			this->removeFromParent();
			return true;
		}
		log::info("editor pointer created successfully");
		auto *singleTarget = typeinfo_cast<GameObject*>(curTargetObjects.front());
		if (singleTarget == nullptr) {
			log::info("target is empty; connection cancelled");
			this->removeFromParent();
			return true;
		}
		log::info("singleTarget pointer initialized successfully");
		if (bindMode != EXISTING_GROUP){
			log::info("Using not Existing Group branch");
			auto *effectObj = typeinfo_cast<EffectGameObject*>(singleTarget);
			auto *startEffectObj = typeinfo_cast<EffectGameObject*>(startObj);
			if (effectObj != nullptr){
				effectObj->m_isSpawnTriggered = true;
				effectObj->m_isMultiTriggered = true;
			}
			log::info("effectObj initialized successfully");
			if(bindMode == NEXT_FREE && Mod::get()->getSettingValue<bool>("linking-nextFree")){
				log::info("BindMode is NEXT_FREE");
				std::unordered_set<int> usedGroups;
				targetGroup = editor->getNextFreeGroupID(usedGroups);
				startEffectObj->setTargetID(targetGroup);
				editor->updateObjectLabel(startEffectObj);
			}
			log::info("finished, just adding singletarget to the group and deselecting");
			singleTarget->addToGroup(targetGroup);
			singleTarget->deselectObject();
		}
		else{
			log::info("using Existing Group branch");
			startObj->addToGroup(singleTarget->getGroupID(0));
			for (auto *target : curTargetObjects){
				auto *effectObj = typeinfo_cast<EffectGameObject*>(target);
				if (effectObj != nullptr){
					effectObj->m_isSpawnTriggered = true;
					effectObj->m_isMultiTriggered = true;
				}
				auto *gameObj = typeinfo_cast<GameObject*>(target);
				if (gameObj != nullptr){
					gameObj->deselectObject();
				}
			}
		}

		log::info("removing from parent...");
		this->removeFromParent();
		return true;
    }

    static BindLineDrawer* create(GameObject *startObj,int groupID, FinishType type){
    	auto ret = new BindLineDrawer();
		if (ret->init()) {
			ret->autorelease();
			ret->startObj = startObj;
			ret->targetGroup = groupID;
			ret->finishType = type;
			return ret;
		}

		delete ret;
		return nullptr;
    }

};



#include <Geode/modify/EditorUI.hpp>

class $modify(ModEditorUI,EditorUI){

bool ccTouchBegan(CCTouch* touch, CCEvent* event) {
    if (ModState::isBinding) {
        auto *drawer = typeinfo_cast<BindLineDrawer*>(LevelEditorLayer::get()->m_objectLayer->getChildByID("bindDrawNode"_spr));
        if (drawer) {
            drawer->finish();
        }
        ModState::isBinding = false;

        return true;
    }
    
    return EditorUI::ccTouchBegan(touch, event);
}



    bool init(LevelEditorLayer *editorLayer){
        if (!EditorUI::init(editorLayer)) return false;

        return true;
    }

};



#include <Geode/modify/LevelEditorLayer.hpp>

class $modify(ModLevelEditorLayer, LevelEditorLayer){
    struct Fields{
        BindLineDrawer* m_drawNode;
    };

    bool init(GJGameLevel *level,bool noUI){
        if (!LevelEditorLayer::init(level, noUI)) return false;

        return true;
    }



    static void startBind(GameObject *object, int groupID){
        auto *drawNode = BindLineDrawer::create(object, groupID, BindLineDrawer::FinishType::SPAWN);
        drawNode->setID("bindDrawNode"_spr);
        LevelEditorLayer::get()->m_objectLayer->addChild(drawNode,999);
        ModState::isBinding = true;
    }

};



#include <Geode/modify/SetupSpawnPopup.hpp>

class $modify(LinkSetupSpawnPopup, SetupSpawnPopup){
    bool init(EffectGameObject* object, CCArray* objects) {
        if (!SetupSpawnPopup::init(object, objects)) return false;
            auto linkBtn = geode::Button::createWithSpriteFrameName("gj_linkBtn_001.png", [this,object](auto sender){
                ModLevelEditorLayer::startBind(object, object->m_targetGroupID);
                this->onClose(sender);
            });
            
            linkBtn->setPosition(CCPoint(170,234.f));
            m_mainLayer->getChildByType<CCMenu>(0)->addChild(linkBtn);
        return true;
    }
};
