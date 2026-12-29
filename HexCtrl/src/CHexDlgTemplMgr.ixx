/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include "../HexCtrl.h"
#include "dep/rapidjson-amalgam.h"
#include "res/HexCtrlRes.h"
#include <Windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <concepts>
#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <random>
#include <ranges>
#include <span>
#include <string>
#include <vector>
#include <unordered_map>
export module HEXCTRL:CHexDlgTemplMgr;

import :HexUtility;

namespace HEXCTRL::INTERNAL {
	struct TEMPLATEFIELD;
	using PCTEMPLATEFIELD = const TEMPLATEFIELD*;
	using PtrTemplateField = std::unique_ptr<TEMPLATEFIELD>;    //Unique ptr for the template field.
	using VecTemplateField = std::vector<PtrTemplateField>;     //Vector of the template fields.
	using PtrVecTemplField = std::unique_ptr<VecTemplateField>; //Unique ptr for the vector of the template fields.
	using UmapCustomType = std::unordered_map<std::uint32_t, VecTemplateField>; //Custom type ID and fields.
	using PCVecTemplateField = const VecTemplateField*;

	//Predefined types of a template field.
	enum class ETemplFieldType : std::uint8_t {
		custom_size, type_custom,
		type_bool, type_int8, type_uint8, type_int16, type_uint16, type_int32,
		type_uint32, type_int64, type_uint64, type_float, type_double, type_time32,
		type_time64, type_filetime, type_systemtime, type_guid
	};

	//Custom type of a template field.
	struct TEMPLATECT {
		std::wstring  wstrTypeName;  //Custom type name.
		std::uint32_t u32TypeID { }; //Custom type ID.
	};
	using VecTemplateCT = std::vector<TEMPLATECT>;

	//Template jump field anchor enum.
	enum class ETemplJumpAnchor : std::uint8_t {
		DATA_START, DATA_END, FIELD_THIS, FIELD_FIRST, OFFSET_CUSTOM
	};

	//Template jump field direction enum.
	enum class ETemplJumpDirection : std::uint8_t {
		JUMP_FORWARD, JUMP_BACKWARD
	};

	//Struct describes jumping properties of the field.
	struct TEMPLATEJUMP {
		std::uint64_t       u64Anchor { };  //Field is used if the eAnchor==OFFSET_CUSTOM.
		std::uint32_t       u32Units { 1 }; //Default unit size is 1 byte, but can be any size.
		ETemplJumpAnchor    eAnchor { };
		ETemplJumpDirection eDirection { };
	};
	using PtrTemplateJump = std::unique_ptr<TEMPLATEJUMP>;

	//Template's field main struct.
	struct TEMPLATEFIELD {
		std::wstring     wstrName;             //Field name.
		std::wstring     wstrDescr;            //Field description.
		VecTemplateField vecNested;            //Vector for nested fields.
		HEXCOLOR         clr;                  //Field Bk and Text color.
		PCTEMPLATEFIELD  pFieldParent { };     //Parent field, in case of nested.
		PtrTemplateJump  pJump { };            //Pointer to a jump struct, if it's a "jump" field.
		std::uint32_t    u32Offset { };        //Field offset relative to the Template's beginning.
		std::uint32_t    u32Size { };          //Field size.
		std::uint32_t    u32CustomTypeID { };  //Field custom-type ID, if eType==type_custom.
		ETemplFieldType  eType { };            //Field type.
		bool             fBigEndian { false }; //Field endianness.
	};

	//Template main struct.
	struct TEMPLATE {
		std::wstring     wstrName;          //Template name.
		std::wstring     wstrFilePath;      //Template file path.
		VecTemplateField vecFields;         //Template fields.
		VecTemplateCT    vecCustomType;     //Custom types of this template.
		std::uint64_t    u64Offset { };     //Offset where template is applied.
		std::uint32_t    u32SizeTotal { };  //Total size of all Template's fields, assigned internally by framework.
		std::uint64_t    u64TemplateID { }; //Template ID, assigned by framework.
	};
	using PCTEMPLATE = const TEMPLATE*;

	//This is the main class for HexCtrl templates.
	class CHexTemplates {
	public:
		struct PARSEFIELDS; //Forward declaration.
		auto ApplyTemplate(const wchar_t* pwszFilePath, std::uint64_t u64Offset) -> std::optional<std::uint64_t>;
		void DisapplyAll();
		[[nodiscard]] auto GetAllApplied()const -> VecHexTemplateApplied;
		[[nodiscard]] auto GetTemplateByID(std::uint64_t u64TemplateID)const -> PCTEMPLATE;
		[[nodiscard]] auto GetTemplateByOffset(std::uint64_t u64Offset)const -> PCTEMPLATE;
		[[nodiscard]] bool HasApplied()const;
		[[nodiscard]] auto HitTest(std::uint64_t u64Offset)const -> PCTEMPLATEFIELD;
		void Initialize(IHexCtrl& HexCtrl);
		void RandomizeTemplateColors(std::uint64_t u64TemplateID)const;
		void RemoveAppliedByFilePath(const wchar_t* pwszFilePath);
		void RemoveAppliedByID(std::uint64_t u64TemplateID);
		[[nodiscard]] static auto JSONColors(const rapidjson::Value* pValue, const char* pszColorName) -> std::optional<COLORREF>;
		[[nodiscard]] static auto JSONIsBigEndianness(const rapidjson::Value* pValue) -> std::optional<bool>;
		[[nodiscard]] static auto JSONFindMember(const rapidjson::Value* pValue, const char* pszName)
			-> std::optional<const rapidjson::Value*>;
		[[nodiscard]] static auto JSONFindMemberAsInt32(const rapidjson::Value* pValue, const char* pszName)
			-> std::optional<int>;
		[[nodiscard]] static auto JSONFindMemberAsUInt32(const rapidjson::Value* pValue, const char* pszName)
			-> std::optional<std::uint32_t>;
		[[nodiscard]] static auto JSONFindMemberAsObject(const rapidjson::Value* pValue, const char* pszName)
			-> std::optional<const rapidjson::Value*>;
		[[nodiscard]] static auto JSONFindMemberAsString(const rapidjson::Value* pValue, const char* pszName)
			-> std::optional<const char*>;
		[[nodiscard]] static auto JSONGetTemplateNameProperty(const wchar_t* pwszFilePath) -> std::wstring;
		[[nodiscard]] static auto JSONParseFields(const PARSEFIELDS& pf) -> std::optional<VecTemplateField>;
		[[nodiscard]] static auto JSONProcess_array(const rapidjson::Value* pValue, const PARSEFIELDS& pf,
			std::span<const PCVecTemplateField> spnScopes) -> std::optional<std::optional<std::uint32_t>>;
		[[nodiscard]] static auto JSONProcess_description(const rapidjson::Value* pValue) -> std::optional<const char*>;
		[[nodiscard]] static auto JSONProcess_jump(const rapidjson::Value* pValue) -> std::optional<TEMPLATEJUMP>;
		[[nodiscard]] static auto JSONProcess_limit(const rapidjson::Value* pValue, std::uint64_t u64ActualData,
			const PARSEFIELDS& pf) -> std::optional<std::optional<std::uint32_t>>;
		[[nodiscard]] static auto JSONProcess_name(const rapidjson::Value* pValue) -> std::optional<const char*>;
		[[nodiscard]] static auto JSONProcess_size(const rapidjson::Value* pValue) -> std::optional<std::uint32_t>;
		[[nodiscard]] static auto JSONProcess_type(const rapidjson::Value* pValue, const PARSEFIELDS& pf,
			const PtrTemplateField& pNewField, std::uint32_t u32FieldOffset, std::uint32_t uArraySize, std::wstring_view wsvNameName)
			-> std::optional<std::optional<std::uint32_t>>;
		[[nodiscard]] static auto TMPLFindFieldName(const VecTemplateField& vecFields, std::wstring_view wsvFieldName)
			-> PCTEMPLATEFIELD;
		[[nodiscard]] static auto TMPLGetDataFromField(const TEMPLATEFIELD* pField, PCTEMPLATE pTemplate, IHexCtrl* pHexCtrl)
			-> std::optional<std::uint64_t>;
		[[nodiscard]] static auto TMPLGetFieldsTotalSize(const VecTemplateField& vecFields) -> std::uint32_t;
	private:
		[[nodiscard]] auto CreateIDForNewTemplate()const -> std::uint64_t;
		[[nodiscard]] auto GetHexCtrl()const -> IHexCtrl*;
	private:
		std::vector<std::unique_ptr<TEMPLATE>> m_vecTemplates; //Applied templates.
		IHexCtrl* m_pHexCtrl { };
	};
}

using namespace HEXCTRL::INTERNAL;

struct CHexTemplates::PARSEFIELDS {
	const rapidjson::Value* pValue { };       //Fields array pointer.
	const UmapCustomType*  pumapCT { };      //Pointer to the map of fields of Custom types.
	PCTEMPLATE           pTemplate { };    //Same for all fields.
	PCTEMPLATEFIELD         pFieldParent { }; //Parent of this field.
	IHexCtrl*               pHexCtrl { };
	HEXCOLOR                clrDefault;       //Default colors, if no colors defined for field.
	bool                    fBigEndian { };   //Default BigEndian value, if no "endianness" defined for field.
};


auto CHexTemplates::ApplyTemplate(const wchar_t* pwszFilePath, std::uint64_t u64Offset)->std::optional<std::uint64_t> {
	if (pwszFilePath == nullptr) {
		ut::DBG_REPORT(L"pwszFilePath == nullptr");
		return std::nullopt;
	}

	std::ifstream ifs(std::filesystem::path { pwszFilePath });
	if (!ifs.is_open()) {
		ut::DBG_REPORT(std::format(L"{}\r\n!ifs.is_open()", pwszFilePath).data());
		return std::nullopt;
	}

	rapidjson::IStreamWrapper isw { ifs };
	rapidjson::Document docJSON;
	docJSON.ParseStream(isw);
	if (docJSON.HasParseError() || !docJSON.IsObject()) {
		ut::DBG_REPORT(std::format(L"{}\r\ndocJSON.HasParseError()", pwszFilePath).data());
		return std::nullopt;
	}

	const auto itTName = docJSON.FindMember("TemplateName");
	if (itTName == docJSON.MemberEnd() || !itTName->value.IsString()) {
		ut::DBG_REPORT(std::format(L"{}\r\nTemplate must have a string type name.", pwszFilePath).data());
		return std::nullopt;
	}

	const auto objData = docJSON.FindMember("Data");
	if (objData == docJSON.MemberEnd() || !objData->value.IsObject()) {
		ut::DBG_REPORT(std::format(L"{}\r\nNo 'Data' object member in the template.", pwszFilePath).data());
		return std::nullopt;
	}

	auto pTemplateUptr = std::make_unique<TEMPLATE>();
	const auto pTemplate = pTemplateUptr.get();
	pTemplate->wstrFilePath = pwszFilePath;
	pTemplate->wstrName = ut::StrToWstr(itTName->value.GetString());
	pTemplate->u64Offset = u64Offset;

	UmapCustomType umapCT;
	const auto lmbParseFields = [&](const rapidjson::Value* pObj, std::wstring_view wsvContext) -> std::optional<VecTemplateField> {
		const auto optFields = JSONFindMember(pObj, "Fields");
		if (!optFields || !(*optFields)->IsArray() || (*optFields)->Empty()) {
			ut::DBG_REPORT(std::format(L"{}\r\nNo 'Fields' array or empty array in {}.", pwszFilePath, wsvContext).data());
			return std::nullopt;
		}

		const PARSEFIELDS pf { .pValue { *optFields }, .pumapCT { &umapCT }, .pTemplate { pTemplate }, .pFieldParent { nullptr },
			.pHexCtrl { GetHexCtrl() }, .clrDefault { .clrBk { JSONColors(pObj, "clrBk").value_or(HEXCOLOR { }.clrBk) },
			.clrText { JSONColors(pObj, "clrText").value_or(HEXCOLOR { }.clrText) } },
			.fBigEndian { JSONIsBigEndianness(pObj).value_or(false) }
		};
		return JSONParseFields(pf);
		};

	if (const auto objCustomTypes = docJSON.FindMember("CustomTypes");
		objCustomTypes != docJSON.MemberEnd() && objCustomTypes->value.IsArray()) {
		for (auto pCustomType = objCustomTypes->value.Begin(); pCustomType != objCustomTypes->value.End(); ++pCustomType) {
			if (!pCustomType->IsObject()) {
				ut::DBG_REPORT(std::format(L"{}\r\nEach 'CustomTypes' array entry must be an Object.", pwszFilePath).data());
				return std::nullopt;
			}

			const auto optTypeName = JSONFindMemberAsString(pCustomType, "TypeName");
			if (!optTypeName) {
				ut::DBG_REPORT(std::format(L"{}\r\nEach array entry (Object) must have a string 'TypeName' property.", pwszFilePath).data());
				return std::nullopt;
			}

			const auto wstrCustomTypeName = ut::StrToWstr(*optTypeName);
			if (std::ranges::find(pTemplate->vecCustomType, wstrCustomTypeName, &TEMPLATECT::wstrTypeName)
				!= pTemplate->vecCustomType.end()) {
				ut::DBG_REPORT(std::format(L"{}\r\nDuplicate CustomType '{}'.", pwszFilePath, wstrCustomTypeName).data());
				return std::nullopt;
			}

			auto optVec = lmbParseFields(pCustomType, std::format(L"CustomType '{}'", wstrCustomTypeName));
			if (!optVec) {
				return std::nullopt; //Something went wrong during template parsing.
			}

			const auto u32CustomTypeID = static_cast<std::uint32_t>(pTemplate->vecCustomType.size() + 1); //ID starts at 1.
			umapCT.try_emplace(u32CustomTypeID, std::move(*optVec));
			pTemplate->vecCustomType.emplace_back(wstrCustomTypeName, u32CustomTypeID);
		}
	}

	auto optVec = lmbParseFields(&objData->value, L"'Data' object");
	if (!optVec) {
		return std::nullopt;
	}

	pTemplate->vecFields = std::move(*optVec);
	const auto& vecFields = pTemplate->vecFields;
	const auto u64Total = std::accumulate(vecFields.cbegin(), vecFields.cend(), std::uint64_t { 0 },
		[](std::uint64_t u64Summ, const std::unique_ptr<TEMPLATEFIELD>& pData) { return u64Summ + pData->u32Size; });
	if (u64Total > (std::numeric_limits<std::uint32_t>::max)()) {
		ut::DBG_REPORT(L"Template total size exceeds 4GB limit.");
		return std::nullopt;
	}
	pTemplate->u32SizeTotal = static_cast<std::uint32_t>(u64Total);
	pTemplate->u64TemplateID = CreateIDForNewTemplate();
	m_vecTemplates.emplace_back(std::move(pTemplateUptr));

	return pTemplate->u64TemplateID;
}

void CHexTemplates::DisapplyAll() {
	m_vecTemplates.clear();
}

auto CHexTemplates::GetAllApplied()const->VecHexTemplateApplied {
	VecHexTemplateApplied vec;
	for (const auto& uptr : m_vecTemplates) {
		vec.emplace_back(HEXTEMPLATEAPPLIED { .wstrFilePath { uptr->wstrFilePath }, .u64Offset { uptr->u64Offset } });
	}

	return vec;
}

auto CHexTemplates::GetTemplateByID(std::uint64_t u64TemplateID)const->PCTEMPLATE {
	const auto it = std::ranges::find_if(m_vecTemplates,
		[u64TemplateID](const std::unique_ptr<TEMPLATE>& uptr) { return uptr->u64TemplateID == u64TemplateID; });
	return it != m_vecTemplates.end() ? it->get() : nullptr;
}

auto CHexTemplates::GetTemplateByOffset(std::uint64_t u64Offset)const->PCTEMPLATE {
	auto viewRev = m_vecTemplates | std::views::reverse;
	const auto it = std::ranges::find_if(viewRev, [u64Offset](const std::unique_ptr<TEMPLATE>& uptr) {
		return u64Offset >= uptr->u64Offset && (u64Offset - uptr->u64Offset) < uptr->u32SizeTotal; });
	return it != viewRev.end() ? it->get() : nullptr;
}

bool CHexTemplates::HasApplied()const {
	return !m_vecTemplates.empty();
}

auto CHexTemplates::HitTest(std::uint64_t u64Offset)const->PCTEMPLATEFIELD {
	const auto pTemplate = GetTemplateByOffset(u64Offset);
	if (pTemplate == nullptr) {
		return nullptr;
	}

	const auto u64OffsetApplied = pTemplate->u64Offset;
	const auto& vecFields = pTemplate->vecFields;
	const auto lmbFind = [u64Offset, u64OffsetApplied](const auto& lmbSelf, const VecTemplateField& vecFields)->PCTEMPLATEFIELD {
		for (const auto& pField : vecFields) {
			//If a template contains a large array, lmbFind recurses into pField->vecNested 
			//and loops linearly through all nested array elements even when u64Offset isn't inside that array.
			//Adding a bounds check at the top of the for loop skips entire structs/arrays in O(1).
			const auto u64FieldStart = u64OffsetApplied + pField->u32Offset;
			const auto u64FieldEnd = u64FieldStart + pField->u32Size;
			if (u64Offset < u64FieldStart || u64Offset >= u64FieldEnd) {
				continue;
			}

			if (pField->vecNested.empty()) {
				return pField.get();
			}
			else {
				if (const auto pFieldInner = lmbSelf(lmbSelf, pField->vecNested); pFieldInner != nullptr) {
					return pFieldInner; //Return only if we Hit a pointer in the inner lambda, continue the loop otherwise.
				}
			}
		}
		return nullptr;
		};
	return lmbFind(lmbFind, vecFields);
}

void CHexTemplates::Initialize(IHexCtrl& HexCtrl) {
	m_pHexCtrl = &HexCtrl;
}

void CHexTemplates::RandomizeTemplateColors(std::uint64_t u64TemplateID)const {
	const auto pTemplate = GetTemplateByID(u64TemplateID);
	if (pTemplate == nullptr)
		return;

	std::mt19937 gen(std::random_device { }());
	std::uniform_int_distribution<unsigned int> distrib(50, 230);
	const auto lmbRndColors = [&distrib, &gen](const auto& lmbSelf, const VecTemplateField& vecFields)->void {
		for (const auto& pField : vecFields) {
			if (pField->vecNested.empty()) {
				pField->clr.clrBk = RGB(distrib(gen), distrib(gen), distrib(gen));
			}
			else {
				lmbSelf(lmbSelf, pField->vecNested);
			}
		}
		};

	lmbRndColors(lmbRndColors, pTemplate->vecFields);
}

void CHexTemplates::RemoveAppliedByFilePath(const wchar_t* pwszFilePath) {
	std::erase_if(m_vecTemplates, [pwszFilePath](const std::unique_ptr<TEMPLATE>& uptr) {
		return uptr->wstrFilePath == pwszFilePath; });
}

void CHexTemplates::RemoveAppliedByID(std::uint64_t u64TemplateID) {
	std::erase_if(m_vecTemplates, [u64TemplateID](const std::unique_ptr<TEMPLATE>& uptr) {
		return uptr->u64TemplateID == u64TemplateID; });
}

auto CHexTemplates::JSONColors(const rapidjson::Value* pValue, const char* pszColorName)->std::optional<COLORREF> {
	const auto optClr = CHexTemplates::JSONFindMemberAsString(pValue, pszColorName);
	if (!optClr) {
		return std::nullopt;
	}

	const std::string_view sv { *optClr };
	if (sv.size() != 7 || sv[0] != '#') {
		return std::nullopt;
	}

	const auto optR = stn::StrToUInt32(sv.substr(1, 2), 16);
	const auto optG = stn::StrToUInt32(sv.substr(3, 2), 16);
	const auto optB = stn::StrToUInt32(sv.substr(5, 2), 16);
	if (!optR || !optG || !optB) {
		return std::nullopt;
	}

	return RGB(*optR, *optG, *optB);
}

auto CHexTemplates::JSONFindMember(const rapidjson::Value* pValue, const char* pszName)->std::optional<const rapidjson::Value*> {
	const auto itMember = pValue->FindMember(pszName);
	return itMember != pValue->MemberEnd() ? std::optional<const rapidjson::Value*>{ &itMember->value } : std::nullopt;
}

auto CHexTemplates::JSONFindMemberAsInt32(const rapidjson::Value* pValue, const char* pszName)->std::optional<int> {
	const auto optMember = JSONFindMember(pValue, pszName);
	return (optMember && (*optMember)->IsInt()) ? std::optional<int>{(*optMember)->GetInt()} : std::nullopt;
}

auto CHexTemplates::JSONFindMemberAsUInt32(const rapidjson::Value* pValue, const char* pszName)->std::optional<std::uint32_t> {
	const auto optMember = JSONFindMember(pValue, pszName);
	return (optMember && (*optMember)->IsUint()) ? std::optional<std::uint32_t>{(*optMember)->GetUint()} : std::nullopt;
}

auto CHexTemplates::JSONFindMemberAsObject(const rapidjson::Value* pValue, const char* pszName)
->std::optional<const rapidjson::Value*> {
	const auto optMember = JSONFindMember(pValue, pszName);
	return (optMember && (*optMember)->IsObject()) ? std::optional<const rapidjson::Value*>{*optMember} : std::nullopt;
}

auto CHexTemplates::JSONFindMemberAsString(const rapidjson::Value* pValue, const char* pszName)->std::optional<const char*> {
	const auto optMember = JSONFindMember(pValue, pszName);
	return (optMember && (*optMember)->IsString()) ? std::optional<const char*>{(*optMember)->GetString()} : std::nullopt;
}

auto CHexTemplates::JSONGetTemplateNameProperty(const wchar_t* pwszFilePath)->std::wstring {
	if (pwszFilePath == nullptr) {
		ut::DBG_REPORT(L"pwszFilePath == nullptr");
		return { };
	}

	std::ifstream ifs(std::filesystem::path { pwszFilePath });
	if (!ifs.is_open()) {
		ut::DBG_REPORT(std::format(L"{}\r\n!ifs.is_open()", pwszFilePath).data());
		return { };
	}

	rapidjson::IStreamWrapper isw { ifs };
	rapidjson::Document docJSON;
	docJSON.ParseStream(isw);
	if (docJSON.HasParseError() || !docJSON.IsObject()) {
		ut::DBG_REPORT(std::format(L"{}\r\ndocJSON.HasParseError()", pwszFilePath).data());
		return { };
	}

	const auto itTName = docJSON.FindMember("TemplateName");
	if (itTName == docJSON.MemberEnd() || !itTName->value.IsString()) {
		ut::DBG_REPORT(std::format(L"{}\r\nTemplate must have a string type name.", pwszFilePath).data());
		return { };
	}

	return ut::StrToWstr(itTName->value.GetString());
}

auto CHexTemplates::JSONIsBigEndianness(const rapidjson::Value* pValue)->std::optional<bool> {
	const auto optEndianness = CHexTemplates::JSONFindMemberAsString(pValue, "endianness");
	if (!optEndianness) {
		return std::nullopt;
	}

	const std::string_view svEndianness = *optEndianness;
	if (svEndianness != "big" && svEndianness != "little") {
		ut::DBG_REPORT(L"Unknown 'endianness'.");
		return std::nullopt;
	}

	return svEndianness == "big";
}

auto CHexTemplates::JSONParseFields(const PARSEFIELDS& pf)->std::optional<VecTemplateField> {
	//This function parses array of fields in JSON, and returns VecTemplateField of these fields, or std::nullopt.
	if (pf.pValue == nullptr || !pf.pValue->IsArray() || pf.pValue->Empty()) {
		ut::DBG_REPORT(L"JSONParseFields error.");
		return std::nullopt;
	}

	using enum ETemplFieldType;
	std::uint32_t u32FirstFieldOffset { 0 }; //Default starting field offset.

	//Active scope stack from outermost (top-level) to innermost nested struct.
	std::vector<PCVecTemplateField> vecScopes;

	VecTemplateField vecFieldsTopLevel;
	const auto lmbRecursive = [&vecScopes](const auto& lmbSelf, const PARSEFIELDS& pf,
		VecTemplateField& vecFields, std::uint32_t& u32FieldOffset)->bool {
			//RAII guard that pushes the current nesting level's field vector onto vecScopes upon entering
			//this recursion frame and guarantees its removal via pop_back() when the frame exits (whether normally
			//or via an early error return). This lets dynamic arrays resolve "sizefield" names across all active
			//ancestor scopes (current struct, parent structs, up to top-level) without risking stale pointers.
			vecScopes.emplace_back(&vecFields);
			struct SCOPEGUARD {
				std::vector<PCVecTemplateField>& vec;
				~SCOPEGUARD() { vec.pop_back(); }
			} guard { vecScopes };

			for (const auto* pField = pf.pValue->Begin(); pField != pf.pValue->End(); ++pField) {
				if (!pField->IsObject()) {
					ut::DBG_REPORT(L"Each 'Fields' array entry must be an Object {}.");
					return false;
				}

				const auto optName = JSONProcess_name(pField);
				if (!optName) {
					ut::DBG_REPORT(L"Each array entry (Object) must have a 'name' property.");
					return false;
				}

				const auto wstrNameName = ut::StrToWstr(*optName); //The 'name' field name.
				auto pNewField = std::make_unique<TEMPLATEFIELD>();
				pNewField->wstrName = wstrNameName;
				pNewField->u32Offset = u32FieldOffset;
				pNewField->clr.clrBk = JSONColors(pField, "clrBk").value_or(pf.clrDefault.clrBk);
				pNewField->clr.clrText = JSONColors(pField, "clrText").value_or(pf.clrDefault.clrText);
				pNewField->pFieldParent = pf.pFieldParent;
				pNewField->eType = type_custom;
				pNewField->fBigEndian = JSONIsBigEndianness(pField).value_or(pf.fBigEndian);

				if (const auto optNestedFields = JSONFindMember(pField, "Fields"); optNestedFields) {
					if (!(*optNestedFields)->IsArray() || (*optNestedFields)->Empty()) {
						ut::DBG_REPORT(L"Each 'Fields' must be a non-empty Array.");
						return false;
					}

					if (JSONFindMember(pField, "array")) {
						ut::DBG_REPORT(L"The 'array' property is not supported with inline 'Fields'; define a CustomType instead.");
						return false;
					}

					//Setting the defaults for the next nested fields.
					PARSEFIELDS pfNested = pf;
					pfNested.pValue = *optNestedFields;
					pfNested.clrDefault = pNewField->clr;
					pfNested.pFieldParent = pNewField.get();
					pfNested.fBigEndian = pNewField->fBigEndian;

					//Recursion for nested fields starts here.
					if (!lmbSelf(lmbSelf, pfNested, pNewField->vecNested, u32FieldOffset)) {
						return false;
					}

					pNewField->u32Size = TMPLGetFieldsTotalSize(pNewField->vecNested); //Total size of all nested fields.
				}
				else {
					std::uint32_t uArraySize { 0 };
					const auto optArray = JSONProcess_array(pField, pf, vecScopes);
					if (optArray) {
						if (!*optArray) {
							return false;
						}

						uArraySize = **optArray;
						if (uArraySize == 0) {
							ut::DBG_REPORT(L"Arrays with zero size are not allowed.");
							return false;
						}
					}

					if (const auto optDescr = JSONProcess_description(pField); optDescr) {
						pNewField->wstrDescr = ut::StrToWstr(*optDescr);
					}

					if (const auto optJump = JSONProcess_jump(pField); optJump) {
						pNewField->pJump = std::make_unique<TEMPLATEJUMP>(*optJump);
					}

					std::uint32_t u32FieldSize { 0 }; //Current field's size, via "type" or "size" property.
					const auto optType = JSONProcess_type(pField, pf, pNewField, u32FieldOffset, uArraySize, wstrNameName);
					if (optType) {
						if (!*optType) { //The 'type' property was found but with errors.
							return false;
						}

						u32FieldSize = **optType;
					}

					if (u32FieldSize == 0) { //No correct "type" property was found.
						const auto optSize = JSONProcess_size(pField);
						if (!optSize) {
							ut::DBG_REPORT(L"No 'size' or 'type' property was found.");
							return false;
						}

						if (*optSize < 1) {
							ut::DBG_REPORT(L"The 'size' must be > 0.");
							return false;
						}

						u32FieldSize = *optSize;
						pNewField->eType = custom_size;
					}

					if ((uArraySize > 0) && pNewField->eType != type_custom) { //Creating array of standard/default types.
						if (u32FieldSize > (std::numeric_limits<std::uint32_t>::max)() / uArraySize) {
							ut::DBG_REPORT(L"Array size exceeds 4GB limit.");
							return false;
						}

						pNewField->vecNested.reserve(uArraySize);
						for (auto uArrIndex = 0U; uArrIndex < uArraySize; ++uArrIndex) {
							const auto& pFieldArray = pNewField->vecNested.emplace_back(std::make_unique<TEMPLATEFIELD>());
							pFieldArray->wstrName = std::format(L"{}[{}]", wstrNameName, uArrIndex);
							pFieldArray->u32Offset = u32FieldOffset + (uArrIndex * u32FieldSize);
							pFieldArray->u32Size = u32FieldSize;
							pFieldArray->clr = pNewField->clr;
							pFieldArray->pFieldParent = pNewField.get();
							pFieldArray->pJump = pNewField->pJump != nullptr ?
								std::make_unique<TEMPLATEJUMP>(*pNewField->pJump) : nullptr;
							pFieldArray->eType = pNewField->eType;
							pFieldArray->u32CustomTypeID = pNewField->u32CustomTypeID;
							pFieldArray->fBigEndian = pNewField->fBigEndian;
						}
						//Clear pJump on the array root node because jump behavior is cloned into each individual
						//array element above, and array root entries never act as clickable jump links.
						pNewField->pJump.reset();
						pNewField->wstrName = std::format(L"{}[{}]", wstrNameName, uArraySize);
						u32FieldSize *= uArraySize;
					}

					if (u32FieldSize > (std::numeric_limits<std::uint32_t>::max)() - u32FieldOffset) {
						ut::DBG_REPORT(L"Field offset exceeds 4GB limit.");
						return false;
					}

					pNewField->u32Size = u32FieldSize;
					u32FieldOffset += u32FieldSize;
				}
				vecFields.emplace_back(std::move(pNewField));
			}

			return true;
		};

	try {
		if (!lmbRecursive(lmbRecursive, pf, vecFieldsTopLevel, u32FirstFieldOffset)) {
			return std::nullopt;
		}
	}
	catch (...) {
		vecFieldsTopLevel.clear();
		ut::DBG_REPORT(L"Exception from lmbRecursive.");
		return std::nullopt;
	}

	return vecFieldsTopLevel;
}

auto CHexTemplates::JSONProcess_array(const rapidjson::Value* pValue, const PARSEFIELDS& pf,
	std::span<const PCVecTemplateField> spnScopes) -> std::optional<std::optional<std::uint32_t>> {
	//The first (outer) std::nullopt means no such field was found.
	//The second (inner) std::nullopt means the field was found, but with parsing errors.

	const auto optArray = JSONFindMember(pValue, "array");
	if (!optArray) {
		return std::nullopt;
	}

	//The "array" field can be a uint or an Object.
	if ((*optArray)->IsUint()) { //Array is a plain uint.
		return (*optArray)->GetUint();
	}

	if ((*optArray)->IsObject()) { //Array is an object.
		const auto pArrayObj = *optArray;
		const auto optSizeFieldName = JSONFindMemberAsString(pArrayObj, "sizefield");
		if (!optSizeFieldName) {
			ut::DBG_REPORT(L"Each 'array' object entry must have a 'sizefield' property.");
			return std::optional<std::uint32_t>{ std::nullopt };
		}

		//Field name to get the size of the array from.
		const auto wstrSizeFieldName = ut::StrToWstr(*optSizeFieldName);

		//Search from innermost active scope (current struct) outward to top-level fields.
		PCTEMPLATEFIELD pSizeField { nullptr };
		for (const auto pVecScope : spnScopes | std::views::reverse) {
			pSizeField = TMPLFindFieldName(*pVecScope, wstrSizeFieldName);
			if (pSizeField != nullptr) {
				break;
			}
		}

		if (pSizeField == nullptr) {
			ut::DBG_REPORT(std::format(L"Field '{}' could not be found.", wstrSizeFieldName).data());
			return std::optional<std::uint32_t>{ std::nullopt };
		}

		if (!pf.pHexCtrl->IsDataSet()) {
			ut::DBG_REPORT(L"Dynamic templates require data to be set in order to work.");
			return std::optional<std::uint32_t>{ std::nullopt };
		}

		const auto optData = TMPLGetDataFromField(pSizeField, pf.pTemplate, pf.pHexCtrl);
		if (!optData) {
			ut::DBG_REPORT(L"Could not retrieve the data from the HexCtrl.");
			return std::optional<std::uint32_t>{ std::nullopt };
		}

		if (const auto optLimitData = JSONProcess_limit(pArrayObj, *optData, pf); optLimitData) {
			if (!*optLimitData) {
				return std::optional<std::uint32_t>{ std::nullopt };
			}

			return static_cast<std::uint32_t>(**optLimitData);
		}

		if (*optData > (std::numeric_limits<std::uint32_t>::max)()) {
			ut::DBG_REPORT(L"Dynamic array size exceeds 32-bit limit.");
			return std::optional<std::uint32_t>{ std::nullopt };
		}

		return static_cast<std::uint32_t>(*optData); //If no "limit" object found we just return back the actual data.
	}

	ut::DBG_REPORT(L"The 'array' property must be an unsigned integer or an Object {}.");
	return std::optional<std::uint32_t>{ std::nullopt };
}

auto CHexTemplates::JSONProcess_description(const rapidjson::Value* pValue)->std::optional<const char*> {
	return JSONFindMemberAsString(pValue, "description");
}

auto CHexTemplates::JSONProcess_jump(const rapidjson::Value* pValue)->std::optional<TEMPLATEJUMP> {
	const auto optJump = JSONFindMemberAsObject(pValue, "jump");
	if (!optJump)
		return std::nullopt;

	//The "anchor" is a mandatory field.
	const auto optAnchor = JSONFindMemberAsString(*optJump, "anchor");
	if (!optAnchor) {
		ut::DBG_REPORT(L"The mandatory 'anchor' field is missing.");
		return std::nullopt;
	}

	using enum ETemplJumpAnchor;
	using enum ETemplJumpDirection;
	TEMPLATEJUMP htj;

	if (ut::IsEqualNoCase(*optAnchor, "datastart")) {
		htj.eAnchor = DATA_START;
	}
	else if (ut::IsEqualNoCase(*optAnchor, "dataend")) {
		htj.eAnchor = DATA_END;
		htj.eDirection = JUMP_BACKWARD; //Default backward when anchored at the end of data.
	}
	else if (ut::IsEqualNoCase(*optAnchor, "fieldthis") || ut::IsEqualNoCase(*optAnchor, "here")) {
		htj.eAnchor = FIELD_THIS;
	}
	else if (ut::IsEqualNoCase(*optAnchor, "fieldfirst") || ut::IsEqualNoCase(*optAnchor, "structstart")) {
		htj.eAnchor = FIELD_FIRST;
	}
	else if (const auto optOffset = stn::StrToUInt64(*optAnchor); optOffset) {
		htj.eAnchor = OFFSET_CUSTOM;
		htj.u64Anchor = *optOffset;
	}
	else {
		ut::DBG_REPORT(L"Unknown 'anchor' specifier in 'jump'.");
		return std::nullopt;
	}

	if (const auto optDirection = JSONFindMemberAsString(*optJump, "direction"); optDirection) {
		if (ut::IsEqualNoCase(*optDirection, "backward")) {
			htj.eDirection = JUMP_BACKWARD;
		}
		else if (ut::IsEqualNoCase(*optDirection, "forward")) {
			htj.eDirection = JUMP_FORWARD;
		}
		else {
			ut::DBG_REPORT(L"Unknown 'direction' specifier in 'jump'.");
			return std::nullopt;
		}
	}

	if (const auto optUnits = JSONFindMemberAsString(*optJump, "units"); optUnits) {
		if (ut::IsEqualNoCase(*optUnits, "byte")) {
			htj.u32Units = 1;
		}
		else if (ut::IsEqualNoCase(*optUnits, "word")) {
			htj.u32Units = 2;
		}
		else if (ut::IsEqualNoCase(*optUnits, "dword")) {
			htj.u32Units = 4;
		}
		else if (ut::IsEqualNoCase(*optUnits, "qword")) {
			htj.u32Units = 8;
		}
		else if (const auto optValue = stn::StrToUInt32(*optUnits); optValue && *optValue > 0) {
			htj.u32Units = *optValue;
		}
		else {
			ut::DBG_REPORT(L"Incorrect 'units' specifier in 'jump'.");
			return std::nullopt;
		}
	}

	return htj;
}

auto CHexTemplates::JSONProcess_limit(const rapidjson::Value* pValue, std::uint64_t u64ActualData, const PARSEFIELDS& pf)
->std::optional<std::optional<std::uint32_t>> {
	//Finds and parses "limit" object, comparing its min/max properties against u64ActualData.
	const auto optLimit = JSONFindMemberAsObject(pValue, "limit");
	if (!optLimit) {
		return std::nullopt;
	}

	const auto pLimitObj = *optLimit;
	std::uint32_t u32LimitMin { 0 };
	if (const auto optLimitMin = JSONFindMemberAsUInt32(pLimitObj, "min"); optLimitMin) {
		u32LimitMin = *optLimitMin;
	}

	std::uint32_t u32LimitMax { 0xFFFFFFFFUL };
	if (const auto optLimitMax = JSONFindMemberAsUInt32(pLimitObj, "max"); optLimitMax) {
		u32LimitMax = *optLimitMax;
	}

	//Ad hoc enum.
	enum class EOnBeyond : std::uint8_t { DO_STOP, DO_ASK, USE_LIMIT } eBeyond { EOnBeyond::DO_STOP };
	using enum EOnBeyond;
	if (const auto optOnBeyond = JSONFindMemberAsString(pLimitObj, "onbeyond"); optOnBeyond) {
		const std::string_view svOnBeyond = *optOnBeyond;
		if (svOnBeyond == "stop") {
			eBeyond = DO_STOP;
		}
		else if (svOnBeyond == "ask") {
			eBeyond = DO_ASK;
		}
		else if (svOnBeyond == "uselimit") {
			eBeyond = USE_LIMIT;
		}
		else {
			ut::DBG_REPORT(L"Unknown 'onbeyond' specifier.");
			return std::optional<std::uint32_t>{ std::nullopt };
		}
	}

	//If the actual data is beyond limits.
	if ((u64ActualData < u32LimitMin) || (u64ActualData > u32LimitMax)) {
		const auto optSizeField = JSONFindMemberAsString(pValue, "sizefield");
		const auto wstrSizeFieldName = optSizeField ? ut::StrToWstr(*optSizeField) : std::wstring { L"<unknown>" };

		switch (eBeyond) {
		case DO_STOP:
			ut::DBG_REPORT(std::format(L"Actual data is beyond the limit in the '{}' field.", wstrSizeFieldName).data());
			return std::optional<std::uint32_t>{ std::nullopt };
		case DO_ASK:
		{
			const GDIUT::CWnd wndHex = pf.pHexCtrl->GetHWND();
			const HEXTEMPLATELIMIT htl {
				.hdr { .hwndFrom { wndHex }, .idFrom { static_cast<UINT>(wndHex.GetDlgCtrlID()) }, .code { HEXCTRL_MSG_TEMPLATELIMIT } },
				.wstrTemplateName { pf.pTemplate->wstrName }, .wstrSizeFieldName { wstrSizeFieldName },
				.u64LimitMin { u32LimitMin }, .u64LimitMax { u32LimitMax }, .u64ActualData { u64ActualData } };
			ut::ParentNotify(wndHex, htl);
			if (htl.fCancel || htl.u64ActualData > (std::numeric_limits<std::uint32_t>::max)()) {
				return std::optional<std::uint32_t>{ std::nullopt };
			}
			return static_cast<std::uint32_t>(htl.u64ActualData);
		}
		case USE_LIMIT:
			return (u64ActualData < u32LimitMin) ? u32LimitMin : u32LimitMax;
		default:
			break;
		}
	}

	return static_cast<std::uint32_t>(u64ActualData);
}

auto CHexTemplates::JSONProcess_name(const rapidjson::Value* pValue)->std::optional<const char*> {
	return JSONFindMemberAsString(pValue, "name");
}

auto CHexTemplates::JSONProcess_size(const rapidjson::Value* pValue)->std::optional<std::uint32_t> {
	return JSONFindMemberAsUInt32(pValue, "size");
}

auto CHexTemplates::JSONProcess_type(const rapidjson::Value* pValue, const PARSEFIELDS& pf, const PtrTemplateField& pNewField,
	std::uint32_t u32FieldOffset, std::uint32_t uArraySize, std::wstring_view wsvNameName)->std::optional<std::optional<std::uint32_t>> {
	using enum ETemplFieldType;

	//Mapping from the JSON 'type' string to ETemplFieldType enum.
	//All type names here are in lower case, but in JSON file they can be in any case.
	//We transform all names from JSON to lower case before comparing.
	static const std::unordered_map<std::string_view, ETemplFieldType> umapStrToEType {
		{ "bool", type_bool },
		{ "int8", type_int8 }, { "char", type_int8 },
		{ "uint8", type_uint8 }, { "unsigned char", type_uint8 }, { "byte", type_uint8 },
		{ "int16", type_int16 }, { "short", type_int16 },
		{ "uint16", type_uint16 }, { "unsigned short", type_uint16 }, { "word", type_uint16 },
		{ "int32", type_int32 }, { "long", type_int32 }, { "int", type_int32 },
		{ "uint32", type_uint32 }, { "unsigned long", type_uint32 }, { "unsigned int", type_uint32 }, { "dword", type_uint32 },
		{ "int64", type_int64 }, { "long long", type_int64 },
		{ "uint64", type_uint64 }, { "unsigned long long", type_uint64 }, { "qword", type_uint64 },
		{ "float", type_float }, { "double", type_double },
		{ "time32_t", type_time32 }, { "time64_t", type_time64 },
		{ "filetime", type_filetime }, { "systemtime", type_systemtime }, { "guid", type_guid } };
	static const std::unordered_map<ETemplFieldType, std::uint32_t> umapTypeToSize { //Types sizes.
		{ type_bool, static_cast<std::uint32_t>(sizeof(bool)) }, { type_int8, static_cast<std::uint32_t>(sizeof(char)) },
		{ type_uint8, static_cast<std::uint32_t>(sizeof(char)) }, { type_int16, static_cast<std::uint32_t>(sizeof(short)) },
		{ type_uint16, static_cast<std::uint32_t>(sizeof(short)) }, { type_int32, static_cast<std::uint32_t>(sizeof(int)) },
		{ type_uint32, static_cast<std::uint32_t>(sizeof(int)) }, { type_int64, static_cast<std::uint32_t>(sizeof(long long)) },
		{ type_uint64, static_cast<std::uint32_t>(sizeof(long long)) }, { type_float, static_cast<std::uint32_t>(sizeof(float)) },
		{ type_double, static_cast<std::uint32_t>(sizeof(double)) }, { type_time32, static_cast<std::uint32_t>(sizeof(__time32_t)) },
		{ type_time64, static_cast<std::uint32_t>(sizeof(__time64_t)) }, { type_filetime, static_cast<std::uint32_t>(sizeof(FILETIME)) },
		{ type_systemtime, static_cast<std::uint32_t>(sizeof(SYSTEMTIME)) }, { type_guid, static_cast<std::uint32_t>(sizeof(GUID)) }
	};

	const auto optType = JSONFindMember(pValue, "type");
	if (!optType)
		return std::nullopt;

	if (!(*optType)->IsString()) {
		ut::DBG_REPORT(L"Field 'type' must be a string.");
		return std::optional<std::uint32_t>{ std::nullopt };
	}

	const auto pszType = (*optType)->GetString();
	std::string strTypeLowerCase = pszType; //Lowering the case of the 'type' string.
	std::ranges::transform(strTypeLowerCase, strTypeLowerCase.begin(), [](char ch) {
		return static_cast<char>(std::tolower(static_cast<unsigned char>(ch))); });

	//If it's any standard type.
	if (const auto itMapType = umapStrToEType.find(strTypeLowerCase); itMapType != umapStrToEType.end()) {
		pNewField->eType = itMapType->second;
		return umapTypeToSize.at(itMapType->second);
	}

	//If it's not any standard type, we try to find custom type with the given name.
	const auto wstrTypeName = ut::StrToWstr(pszType);
	const auto& vecCTypes = pf.pTemplate->vecCustomType;
	const auto itVecCT = std::ranges::find_if(vecCTypes, [&wstrTypeName](const TEMPLATECT& ct) {
		return ct.wstrTypeName == wstrTypeName; });
	if (itVecCT == vecCTypes.end()) {
		ut::DBG_REPORT(std::format(L"Unknown type '{}' of the field '{}'.", wstrTypeName, wsvNameName).data());
		return std::optional<std::uint32_t>{ std::nullopt };
	}

	pNewField->u32CustomTypeID = itVecCT->u32TypeID; //Custom type ID.
	pNewField->eType = type_custom;

	const auto& vecCustomFields = pf.pumapCT->at(itVecCT->u32TypeID);
	const auto u32SingleCTSize = TMPLGetFieldsTotalSize(vecCustomFields);
	if (u32SingleCTSize == 0) {
		ut::DBG_REPORT(L"Custom type total size cannot be zero.");
		return std::optional<std::uint32_t>{ std::nullopt };
	}

	//Lambda for deep copy Custom type with overflow protection.
	const auto lmbCopyCT = [](const auto& lmbSelf, const VecTemplateField& vecCustomFields,
		const PtrTemplateField& pField, std::uint32_t& u32Offset)->bool {
			pField->vecNested.reserve(vecCustomFields.size());
			for (const auto& pCustomField : vecCustomFields) {
				const auto& pNewField = pField->vecNested.emplace_back(std::make_unique<TEMPLATEFIELD>());
				const auto& CFClr = pCustomField->clr;
				pNewField->wstrName = pCustomField->wstrName;
				pNewField->wstrDescr = pCustomField->wstrDescr;
				pNewField->u32Offset = u32Offset;
				pNewField->u32Size = pCustomField->u32Size;
				pNewField->clr.clrBk = CFClr.clrBk == HEXCOLOR { }.clrBk ? pField->clr.clrBk : CFClr.clrBk;
				pNewField->clr.clrText = CFClr.clrText == HEXCOLOR { }.clrText ? pField->clr.clrText : CFClr.clrText;
				pNewField->pFieldParent = pField.get();
				pNewField->pJump = pCustomField->pJump != nullptr ? std::make_unique<TEMPLATEJUMP>(*pCustomField->pJump) :
					(pField->pJump != nullptr ? std::make_unique<TEMPLATEJUMP>(*pField->pJump) : nullptr);
				pNewField->eType = pCustomField->eType;
				pNewField->u32CustomTypeID = pCustomField->u32CustomTypeID;
				pNewField->fBigEndian = pCustomField->fBigEndian;

				if (pCustomField->vecNested.empty()) {
					if (pCustomField->u32Size > (std::numeric_limits<std::uint32_t>::max)() - u32Offset) {
						ut::DBG_REPORT(L"Custom type offset exceeds 4GB limit.");
						return false;
					}
					u32Offset += pCustomField->u32Size;
				}
				else {
					if (!lmbSelf(lmbSelf, pCustomField->vecNested, pNewField, u32Offset)) {
						return false;
					}
				}
			}
			return true;
		};

	auto u32OffsetCustomType = u32FieldOffset;
	if (uArraySize == 0) { //No array.
		if (!lmbCopyCT(lmbCopyCT, vecCustomFields, pNewField, u32OffsetCustomType)) {
			return std::optional<std::uint32_t>{ std::nullopt };
		}
	}
	else { //Creating array of Custom types.
		if (u32SingleCTSize > (std::numeric_limits<std::uint32_t>::max)() / uArraySize) {
			ut::DBG_REPORT(L"Custom type array size exceeds 4GB limit.");
			return std::optional<std::uint32_t>{ std::nullopt };
		}

		pNewField->vecNested.reserve(uArraySize);
		for (auto uArrIndex = 0U; uArrIndex < uArraySize; ++uArrIndex) {
			const auto& pFieldArray = pNewField->vecNested.emplace_back(std::make_unique<TEMPLATEFIELD>());
			pFieldArray->wstrName = std::format(L"{}[{}]", wsvNameName, uArrIndex);
			pFieldArray->u32Offset = u32OffsetCustomType;
			pFieldArray->clr = pNewField->clr;
			pFieldArray->pFieldParent = pNewField.get();
			pFieldArray->pJump = pNewField->pJump != nullptr ? std::make_unique<TEMPLATEJUMP>(*pNewField->pJump) : nullptr;
			pFieldArray->eType = pNewField->eType;
			pFieldArray->u32CustomTypeID = pNewField->u32CustomTypeID;
			pFieldArray->fBigEndian = pNewField->fBigEndian;

			//Copy Custom type fields into the pFieldArray->vecNested.
			if (!lmbCopyCT(lmbCopyCT, vecCustomFields, pFieldArray, u32OffsetCustomType)) {
				return std::optional<std::uint32_t>{ std::nullopt };
			}
			pFieldArray->u32Size = u32SingleCTSize;
		}
		//Clear pJump on the array root node because jump properties are propagated down to each
		//array element (and its inner fields) above, whereas the array container itself is never jumped from.
		pNewField->pJump.reset();
		pNewField->wstrName = std::format(L"{}[{}]", wsvNameName, uArraySize);
	}

	return TMPLGetFieldsTotalSize(pNewField->vecNested);
}

auto CHexTemplates::TMPLGetDataFromField(const TEMPLATEFIELD* pField, PCTEMPLATE pTemplate, IHexCtrl* pHexCtrl)
->std::optional<std::uint64_t> {
	//Retrieves data from HexCtrl by template+pField offset and field size.
	assert(pField != nullptr);
	assert(pTemplate != nullptr);
	assert(pHexCtrl != nullptr);

	if (pField->u32Size == 0) {
		ut::DBG_REPORT(L"Cannot read data from a zero-sized or unparsed field.");
		return std::nullopt;
	}

	const auto u64HexDataSize = pHexCtrl->GetDataSize();
	if (pField->u32Offset > (std::numeric_limits<std::uint64_t>::max)() - pTemplate->u64Offset) {
		return std::nullopt;
	}
	const auto u64FieldOffset = pTemplate->u64Offset + pField->u32Offset;

	const auto lmbReadSigned = [&]<typename TSigned>()->std::optional<std::uint64_t> {
		if (u64FieldOffset > u64HexDataSize || (u64HexDataSize - u64FieldOffset) < sizeof(TSigned)) {
			return std::nullopt;
		}
		auto val = ut::GetIHexTData<TSigned>(*pHexCtrl, u64FieldOffset);
		if constexpr (sizeof(TSigned) > 1) {
			if (pField->fBigEndian) {
				val = ut::ByteSwap(val);
			}
		}
		if (val < 0) {
			ut::DBG_REPORT(L"Negative size field value is not allowed.");
			return std::nullopt;
		}
		return static_cast<std::uint64_t>(val);
	};

	const auto lmbReadUnsigned = [&]<typename TUnsigned>()->std::optional<std::uint64_t> {
		if (u64FieldOffset > u64HexDataSize || (u64HexDataSize - u64FieldOffset) < sizeof(TUnsigned)) {
			return std::nullopt;
		}
		auto val = ut::GetIHexTData<TUnsigned>(*pHexCtrl, u64FieldOffset);
		if constexpr (sizeof(TUnsigned) > 1) {
			if (pField->fBigEndian) {
				val = ut::ByteSwap(val);
			}
		}
		return val;
	};

	using enum ETemplFieldType;
	switch (pField->eType) {
	case type_int8:
		return lmbReadSigned.template operator() < std::int8_t > ();
	case type_uint8:
		return lmbReadUnsigned.template operator() < std::uint8_t > ();
	case type_int16:
		return lmbReadSigned.template operator() < std::int16_t > ();
	case type_uint16:
		return lmbReadUnsigned.template operator() < std::uint16_t > ();
	case type_int32:
		return lmbReadSigned.template operator() < std::int32_t > ();
	case type_uint32:
		return lmbReadUnsigned.template operator() < std::uint32_t > ();
	case type_int64:
		return lmbReadSigned.template operator() < std::int64_t > ();
	case type_uint64:
		return lmbReadUnsigned.template operator() < std::uint64_t > ();
	default:
		ut::DBG_REPORT(L"Only integral types are allowed as field types.");
		return std::nullopt;
	}
}

auto CHexTemplates::TMPLFindFieldName(const VecTemplateField& vecFields, std::wstring_view wsvFieldName)->PCTEMPLATEFIELD {
	//Recursively searches for the field name wsvFieldName in all template fields (TEMPLATEFIELD::wstrName).
	if (const auto it = std::ranges::find(vecFields, wsvFieldName, &TEMPLATEFIELD::wstrName); it != vecFields.end()) {
		return it->get(); //We found the "wsvFieldName" as a template field name.
	}

	for (const auto& uptr : vecFields) {
		if (const auto pField = TMPLFindFieldName(uptr->vecNested, wsvFieldName); pField != nullptr) {
			return pField;
		}
	}

	return nullptr;
}

auto CHexTemplates::TMPLGetFieldsTotalSize(const VecTemplateField& vecFields)->std::uint32_t {
	//This method counts total size of all fields in the vecFields recursively.
	return std::accumulate(vecFields.begin(), vecFields.end(), std::uint32_t { 0 },
		[](std::uint32_t u32Summ, const std::unique_ptr<TEMPLATEFIELD>& pField) {
			if (!pField->vecNested.empty()) {
				return u32Summ + TMPLGetFieldsTotalSize(pField->vecNested);
			}
			return u32Summ + pField->u32Size; });
}


//Private methods.

auto CHexTemplates::CreateIDForNewTemplate()const->std::uint64_t {
	std::uint64_t u64TemplateID = 1; //TemplateID starts at 1.
	if (const auto it = std::max_element(m_vecTemplates.begin(), m_vecTemplates.end(),
		[](const std::unique_ptr<TEMPLATE>& p1, const std::unique_ptr<TEMPLATE>& p2) {
			return p1->u64TemplateID < p2->u64TemplateID; }); it != m_vecTemplates.end()) {
		u64TemplateID = it->get()->u64TemplateID + 1; //Increasing next Template's ID by 1.
	}

	return u64TemplateID;
}

auto CHexTemplates::GetHexCtrl()const->IHexCtrl* {
	return m_pHexCtrl;
}


namespace HEXCTRL::INTERNAL {
	class CHexDlgTemplMgr final : public IHexTemplates, LISTEX::IListExVirtual {
	public:
		bool AddTemplateFile(const wchar_t* pwszFilePath)override;
		void ApplyCurr(std::uint64_t u64Offset);
		auto ApplyTemplate(const wchar_t* pwszFilePath, std::uint64_t u64Offset) -> std::optional<std::uint64_t> override;
		void CreateDlg()const;
		void DestroyDlg();
		void DisapplyAll()override;
		void DisapplyByID(std::uint64_t u64TemplateID)override;
		void DisapplyByOffset(std::uint64_t u64Offset)override;
		[[nodiscard]] auto GetAllApplied()const -> VecHexTemplateApplied override;
		[[nodiscard]] auto GetDlgItemHandle(EHexDlgItem eItem)const -> HWND;
		[[nodiscard]] auto GetTemplateFilesList()const -> std::vector<std::wstring> override;
		[[nodiscard]] auto GetHWND()const -> HWND;
		[[nodiscard]] bool HasCurrent()const;
		[[nodiscard]] bool HasApplied()const;
		[[nodiscard]] auto HitTest(std::uint64_t u64Offset)const -> PCTEMPLATEFIELD; //Template hit-test by offset.
		void Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes);
		[[nodiscard]] bool IsShowTooltips()const;
		[[nodiscard]] bool PreTranslateMsg(MSG* pMsg);
		[[nodiscard]] auto ProcessMsg(const MSG& msg) -> INT_PTR;
		void RemoveAllTemplates()override;
		void RemoveTemplateFile(const wchar_t* pwszFilePath)override;
		void SetColorTheme(const HEXTHEMECOLORS* pTheme);
		void SetDlgProperties(std::uint64_t u64Flags);
		void ShowTooltips(bool fShow)override;
		void ShowWindow(int iCmdShow);
		void UpdateData();
	private:
		struct TEMPLFILE;
		void CreateArrows();
		[[nodiscard]] auto GetHexCtrl()const -> IHexCtrl*;
		[[nodiscard]] auto GetComboCurrTemplateFilePath()const -> const wchar_t*;
		[[nodiscard]] auto GetTemplateFromTree(HTREEITEM hTreeItem)const -> PCTEMPLATE;
		[[nodiscard]] auto GetTreeItemFromListItem(int iListItem)const -> HTREEITEM;
		[[nodiscard]] auto GetTreeSelectedTemplate()const -> PCTEMPLATE;   //Currently selected Template ptr in the tree.
		[[nodiscard]] auto GetTreeSelectedTemplateID()const -> std::uint64_t; //Currently selected TemplateID in the tree.
		[[nodiscard]] bool HasTemplateFiles()const;
		[[nodiscard]] bool IsHighlight()const;
		[[nodiscard]] bool IsMinimized()const;
		[[nodiscard]] bool IsNoEsc()const;
		[[nodiscard]] bool IsShowAsHex()const;
		[[nodiscard]] bool IsSwapEndian()const;
		void OnBnAddTemplate();
		void OnBnRemoveTemplate();
		void OnBnApply();
		void OnCancel();
		void OnCheckHex();
		void OnCheckSwapEndian();
		void OnCheckMin();
		auto OnListExGetColors(HWND hWnd, int iItem, int iSubItem) -> std::optional<LISTEX::LISTEXCOLOR> override;
		void OnOK();
		void OnTemplateApplyDisapply(std::uint64_t u64TemplateID, bool fApply);
		void OnTemplateAddRemove(const TEMPLFILE& tf, bool fAdd, std::wstring_view wsvTemplateName = { });
		void PreTranslateComboTempl(MSG* pMsg);
		void RedrawHexCtrl();
		[[nodiscard]] bool SetDataBool(std::wstring_view wsv, std::uint64_t u64Offset)const;
		template<ut::TSize1248 T>
		[[nodiscard]] bool SetDataNUMBER(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap)const;
		template<typename T>
			requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
		[[nodiscard]] bool SetDataTimeT(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap)const;
		[[nodiscard]] bool SetDataFILETIME(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap)const;
		[[nodiscard]] bool SetDataSYSTEMTIME(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap)const;
		[[nodiscard]] bool SetDataGUID(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap)const;
		void SetDlgButtonsState(); //Enable/disable button states depending on templates existence.
		void SetHexSelByField(PCTEMPLATEFIELD pField);
		template <ut::TSize1248 T>
		void SetTData(T tData, std::uint64_t u64Offset, bool fShouldSwap)const;
		void ShowListDataBool(SpanWchar spnBuf, std::uint8_t u8Data)const;
		template<ut::TSize1248 T>
		void ShowListDataNUMBER(SpanWchar spnBuf, T tData, bool fShouldSwap)const;
		template<typename T>
			requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
		void ShowListDataTimeT(SpanWchar spnBuf, T tTime, bool fShouldSwap)const;
		void ShowListDataFILETIME(SpanWchar spnBuf, FILETIME ft, bool fShouldSwap)const;
		void ShowListDataSYSTEMTIME(SpanWchar spnBuf, SYSTEMTIME st, bool fShouldSwap)const;
		void ShowListDataGUID(SpanWchar spnBuf, GUID guid, bool fShouldSwap)const;
		void UpdateDateTimeFormat();
		void UpdateEditBoxOffsetToCurrHexCaret();
		void UpdateStaticText();
		auto WMActivate(const MSG& msg) -> INT_PTR;
		auto WMCommand(const MSG& msg) -> INT_PTR;
		auto WMClose() -> INT_PTR;
		auto WMCtlColorStatic(const MSG& msg) -> INT_PTR;
		auto WMDestroy() -> INT_PTR;
		auto WMDPIChanged(const MSG& msg) -> INT_PTR;
		auto WMGetDPIScaledSize(const MSG& msg) -> INT_PTR;
		auto WMInitDialog(const MSG& msg) -> INT_PTR;
		auto WMMouseActivate(const MSG& msg) -> INT_PTR;
		auto WMNotify(const MSG& msg) -> INT_PTR;
		void WMNotifyListDblClick(NMHDR* pNMHDR);
		void WMNotifyListEditBegin(NMHDR* pNMHDR);
		void WMNotifyListEnterPressed(NMHDR* pNMHDR);
		void WMNotifyListGetDispInfo(NMHDR* pNMHDR);
		void WMNotifyListHdrRClick(NMHDR* pNMHDR);
		void WMNotifyListItemChanged(NMHDR* pNMHDR);
		void WMNotifyListLinkClick(NMHDR* pNMHDR);
		void WMNotifyListSetData(NMHDR* pNMHDR);
		void WMNotifySplitter(NMHDR* pNMHDR);
		void WMNotifyTreeGetDispInfo(NMHDR* pNMHDR);
		void WMNotifyTreeItemChanged(NMHDR* pNMHDR);
		void WMNotifyTreeLClick(NMHDR* pNMHDR);
		void WMNotifyTreeRClick(NMHDR* pNMHDR);
		auto WMSize(const MSG& msg) -> INT_PTR;
		static auto CALLBACK TreeSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
	private:
		enum class EMenuID : std::uint16_t;
		enum EListColumns : std::int8_t;
		struct TEMPLFILE {
			std::wstring  wstrFilePath;  //File path on disk.
			std::uint32_t u32FileID { }; //Internal unique id of the file path.
		};
		GDIUT::CSplitter m_SplitVert;
		GDIUT::CDynLayout m_DynLayout;
		GDIUT::CWnd m_Wnd;
		GDIUT::CWnd m_WndStatOffset;     //Static text "Template offset:".
		GDIUT::CWnd m_WndStatSize;       //Static text Template size:".
		GDIUT::CWndEdit m_WndEditOffset; //"Offset" edit box.
		GDIUT::CWndBtn m_WndBtnTT;       //Check-box "Show tooltips".
		GDIUT::CWndBtn m_WndBtnMin;      //Check-box min-max.
		GDIUT::CWndBtn m_WndBtnHighl;    //Check-box "Highlight selected".
		GDIUT::CWndBtn m_WndBtnHex;      //Check-box "Hex numbers".
		GDIUT::CWndBtn m_WndBtnEndian;   //Check-box "Swap endian".
		GDIUT::CWndCombo m_WndCmbTempl;  //Currently available templates list.
		GDIUT::CWndTree m_WndTree;       //Tree control.
		GDIUT::CMenu m_MenuTree;         //Menu for the tree control.
		GDIUT::CMenu m_MenuListHdr;      //Menu for the list header.
		GDIUT::CColorTheming m_ColorTheme;
		HINSTANCE m_hInstRes { };
		LISTEX::CListEx m_ListEx;
		CHexTemplates m_templates;       //Main templates object.
		std::vector<TEMPLFILE> m_vecTemplFiles; //Template files list.
		IHexCtrl* m_pHexCtrl { };
		PCVecTemplateField m_pVecFieldsCurr { }; //Currently selected Fields vector.
		HTREEITEM m_hTreeCurrParent { };  //Currently selected Tree node's parent.
		HBITMAP m_hBmpMin { };            //Bitmap for the min checkbox.
		HBITMAP m_hBmpMax { };            //Bitmap for the max checkbox.
		std::uint64_t m_u64Flags { };     //Data from SetDlgProperties.
		std::uint32_t m_u32NextFileID { 1 };
		std::uint32_t m_u32DateFormat { }; //Date format.
		wchar_t m_wchDateSepar { };       //Date separator.
		bool m_fListGuardEvent { false }; //To not proceed with OnListItemChanged, same as pTree->action == TVC_UNKNOWN.
		bool m_fTreeClickedWithMouse { false }; //Indicates that tree item was changed with a mouse.
	};
}

enum class CHexDlgTemplMgr::EMenuID : std::uint16_t {
	IDM_TREE_RNDCOLORS = 0x8000, IDM_TREE_DISAPPLY, IDM_TREE_DISAPPLYALL,
	IDM_LIST_HDR_TYPE, IDM_LIST_HDR_NAME, IDM_LIST_HDR_OFFSET, IDM_LIST_HDR_SIZE,
	IDM_LIST_HDR_DATA, IDM_LIST_HDR_ENDIANNESS, IDM_LIST_HDR_DESCRIPTION, IDM_LIST_HDR_COLORS,
	IDM_COMBOBOX_OPENFILE
};

enum CHexDlgTemplMgr::EListColumns : std::int8_t {
	COL_TYPE = 0, COL_NAME = 1, COL_OFFSET = 2, COL_SIZE = 3,
	COL_DATA = 4, COL_ENDIAN = 5, COL_DESCR = 6, COL_COLORS = 7
};


bool CHexDlgTemplMgr::AddTemplateFile(const wchar_t* pwszFilePath) {
	if (pwszFilePath == nullptr) {
		return false;
	}

	if (const auto it = std::ranges::find(m_vecTemplFiles, pwszFilePath, &TEMPLFILE::wstrFilePath);
		it != m_vecTemplFiles.end()) { //Already exists.
		OnTemplateAddRemove(*it, true);
		return true;
	}

	const auto wstrTemplateName = CHexTemplates::JSONGetTemplateNameProperty(pwszFilePath);
	if (wstrTemplateName.empty()) {
		return false; //No "TemplateName" property, or wrong/incorrect file.
	}

	const auto& tf = m_vecTemplFiles.emplace_back(TEMPLFILE { .wstrFilePath { pwszFilePath },
		.u32FileID { m_u32NextFileID++ } });
	OnTemplateAddRemove(tf, true, wstrTemplateName);

	return true;
}

void CHexDlgTemplMgr::ApplyCurr(std::uint64_t u64Offset) {
	if (!m_Wnd.IsWindow() || !HasCurrent())
		return;

	ApplyTemplate(GetComboCurrTemplateFilePath(), u64Offset);
}

auto CHexDlgTemplMgr::ApplyTemplate(const wchar_t* pwszFilePath, std::uint64_t u64Offset)->std::optional<std::uint64_t> {
	const auto optTemplateID = m_templates.ApplyTemplate(pwszFilePath, u64Offset);
	if (!optTemplateID) { //Valid template IDs start from 1.
		return std::nullopt;
	}

	OnTemplateApplyDisapply(*optTemplateID, true);
	RedrawHexCtrl();

	return optTemplateID;
}

void CHexDlgTemplMgr::CreateDlg()const {
	//m_Wnd is set in the WMInitDialog().
	if (const auto hWnd = ::CreateDialogParamW(m_hInstRes, MAKEINTRESOURCEW(IDD_HEXCTRL_TEMPLMGR),
		m_pHexCtrl->GetHWND(), GDIUT::DlgProc<CHexDlgTemplMgr>, reinterpret_cast<LPARAM>(this));
		hWnd == nullptr) {
		ut::DBG_REPORT(L"CreateDialogParamW failed.");
	}
}

void CHexDlgTemplMgr::DestroyDlg() {
	if (m_Wnd.IsWindow()) {
		m_Wnd.DestroyWindow();
	}
}

void CHexDlgTemplMgr::DisapplyAll() {
	if (m_Wnd.IsWindow()) { //Dialog must be created and alive to work with its members.
		m_WndTree.DeleteAllItems();
		m_ListEx.SetItemCountEx(0);
		UpdateStaticText();
	}

	m_pVecFieldsCurr = nullptr;
	m_hTreeCurrParent = nullptr;
	m_templates.DisapplyAll();
	RedrawHexCtrl();
}

void CHexDlgTemplMgr::DisapplyByID(std::uint64_t u64TemplateID) {
	OnTemplateApplyDisapply(u64TemplateID, false);
	m_templates.RemoveAppliedByID(u64TemplateID);
	RedrawHexCtrl();
}

void CHexDlgTemplMgr::DisapplyByOffset(std::uint64_t u64Offset) {
	if (const auto pAppl = m_templates.GetTemplateByOffset(u64Offset); pAppl != nullptr) {
		OnTemplateApplyDisapply(pAppl->u64TemplateID, false);
		m_templates.RemoveAppliedByID(pAppl->u64TemplateID);
		RedrawHexCtrl();
	}
}

auto CHexDlgTemplMgr::GetAllApplied()const->VecHexTemplateApplied {
	return m_templates.GetAllApplied();
}

auto CHexDlgTemplMgr::GetDlgItemHandle(EHexDlgItem eItem)const->HWND {
	if (!m_Wnd.IsWindow()) {
		return { };
	}

	using enum EHexDlgItem;
	switch (eItem) {
	case TEMPLMGR_CHK_MIN: return m_WndBtnMin;
	case TEMPLMGR_CHK_TT: return m_WndBtnTT;
	case TEMPLMGR_CHK_HGL: return m_WndBtnHighl;
	case TEMPLMGR_CHK_HEX: return m_WndBtnHex;
	case TEMPLMGR_CHK_SWAP: return m_WndBtnEndian;
	default: return { };
	}
}

auto CHexDlgTemplMgr::GetTemplateFilesList()const->std::vector<std::wstring> {
	std::vector<std::wstring> vec;
	vec.reserve(m_vecTemplFiles.size());
	for (const auto& tf : m_vecTemplFiles) {
		vec.emplace_back(tf.wstrFilePath);
	}

	return vec;
}

auto CHexDlgTemplMgr::GetHWND()const->HWND {
	return m_Wnd;
}

bool CHexDlgTemplMgr::HasApplied()const {
	return m_templates.HasApplied();
}

bool CHexDlgTemplMgr::HasCurrent()const {
	return m_Wnd.IsWindow() && HasTemplateFiles();
}

auto CHexDlgTemplMgr::HitTest(std::uint64_t u64Offset)const->PCTEMPLATEFIELD {
	return m_templates.HitTest(u64Offset);
}

void CHexDlgTemplMgr::Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes) {
	m_pHexCtrl = &HexCtrl;
	m_hInstRes = hInstRes;
	m_templates.Initialize(HexCtrl);
}

bool CHexDlgTemplMgr::IsShowTooltips()const {
	return m_WndBtnTT.IsWindow() && m_WndBtnTT.IsChecked();
}

bool CHexDlgTemplMgr::PreTranslateMsg(MSG* pMsg) {
	PreTranslateComboTempl(pMsg);
	return !m_Wnd.IsNull() && m_Wnd.IsDlgMessage(pMsg);
}

auto CHexDlgTemplMgr::ProcessMsg(const MSG& msg)->INT_PTR {
	if (INT_PTR lRes { }; m_ColorTheme.ProcessMsg(msg, lRes)) {
		if (msg.message == WM_CTLCOLORSTATIC) {
			if (const auto hWndFrom = reinterpret_cast<HWND>(msg.lParam); hWndFrom == m_WndStatOffset
				|| hWndFrom == m_WndStatSize) {
				::SetTextColor(reinterpret_cast<HDC>(msg.wParam), m_ColorTheme.GetTheme()->clrDlgAccent);
			}
		}
		return lRes;
	}

	switch (msg.message) {
	case WM_ACTIVATE: return WMActivate(msg);
	case WM_CLOSE: return WMClose();
	case WM_COMMAND: return WMCommand(msg);
	case WM_CTLCOLORSTATIC: return WMCtlColorStatic(msg);
	case WM_DESTROY: return WMDestroy();
	case WM_DPICHANGED: return WMDPIChanged(msg);
	case WM_GETDPISCALEDSIZE: return WMGetDPIScaledSize(msg);
	case WM_INITDIALOG: return WMInitDialog(msg);
	case WM_MOUSEACTIVATE: return WMMouseActivate(msg);
	case WM_NOTIFY: return WMNotify(msg);
	case WM_SIZE: return WMSize(msg);
	default:
		return 0;
	}
}

void CHexDlgTemplMgr::RemoveAllTemplates() {
	DisapplyAll();

	//To exclude any GUI-interaction shenanigans during removing.
	const auto vecCopy = std::move(m_vecTemplFiles);
	m_vecTemplFiles.clear();
	for (const auto& tf : vecCopy) {
		OnTemplateAddRemove(tf, false);
	}
}

void CHexDlgTemplMgr::RemoveTemplateFile(const wchar_t* pwszFilePath) {
	if (pwszFilePath == nullptr) {
		return;
	}

	const auto it = std::ranges::find(m_vecTemplFiles, pwszFilePath, &TEMPLFILE::wstrFilePath);
	if (it == m_vecTemplFiles.end()) {
		return;
	}

	const auto tfCopy = *it; //Local copy of the file path.
	m_vecTemplFiles.erase(it);
	OnTemplateAddRemove(tfCopy, false);
	m_templates.RemoveAppliedByFilePath(tfCopy.wstrFilePath.data());
}

void CHexDlgTemplMgr::SetColorTheme(const HEXTHEMECOLORS* pTheme) {
	m_ColorTheme.Apply(m_Wnd, pTheme);

	if (m_ListEx.IsCreated()) {
		m_ListEx.SetColors(GDIUT::CColorTheming::GetListExColors(pTheme));
		::SetWindowTheme(m_ListEx, pTheme != nullptr ? pTheme->pwszThemeExplorer : nullptr, nullptr);
	}

	if (m_WndTree.IsWindow()) {
		m_WndTree.SendMsg(TVM_SETBKCOLOR, 0, pTheme != nullptr ? static_cast<LPARAM>(pTheme->clrDlgBk) : static_cast<LPARAM>(-1));
		m_WndTree.SendMsg(TVM_SETTEXTCOLOR, 0, pTheme != nullptr ? static_cast<LPARAM>(pTheme->clrDlgText) : static_cast<LPARAM>(-1));
		::SetWindowTheme(m_WndTree, pTheme != nullptr ? pTheme->pwszThemeExplorer : nullptr, nullptr);
		m_WndTree.RedrawWindow();
	}

	if (m_WndBtnMin.IsWindow()) {
		CreateArrows();
	}
}

void CHexDlgTemplMgr::SetDlgProperties(std::uint64_t u64Flags) {
	m_u64Flags = u64Flags;
}

void CHexDlgTemplMgr::ShowTooltips(bool fShow) {
	m_WndBtnTT.SetCheck(fShow);
}

void CHexDlgTemplMgr::ShowWindow(int iCmdShow) {
	if (!m_Wnd.IsWindow()) {
		CreateDlg();
	}

	m_Wnd.ShowWindow(iCmdShow);
}

void CHexDlgTemplMgr::UpdateData() {
	if (!m_Wnd.IsWindow() || !m_Wnd.IsWindowVisible()) {
		return;
	}

	m_ListEx.RedrawWindow();
}


//Private methods.

void CHexDlgTemplMgr::CreateArrows() {
	const auto hDC = m_WndBtnMin.GetDC();
	const auto iWidth = m_WndBtnMin.GetWindowRect().Width();
	const auto iHeight = m_WndBtnMin.GetWindowRect().Height();
	const auto pTheme = m_ColorTheme.GetTheme();
	const COLORREF clrBk = pTheme != nullptr ? pTheme->clrDlgBk : ::GetSysColor(COLOR_3DFACE);
	const COLORREF clrArrow = pTheme != nullptr ? pTheme->clrDlgText : ::GetSysColor(COLOR_GRAYTEXT);
	::DeleteObject(m_hBmpMin);
	::DeleteObject(m_hBmpMax);
	m_hBmpMin = GDIUT::CreateArrowBitmap(hDC, iWidth, iHeight, 1, clrBk, clrArrow);
	m_hBmpMax = GDIUT::CreateArrowBitmap(hDC, iWidth, iHeight, -1, clrBk, clrArrow);
	m_WndBtnMin.ReleaseDC(hDC);
	m_WndBtnMin.SetBitmap(IsMinimized() ? m_hBmpMax : m_hBmpMin);
}

auto CHexDlgTemplMgr::GetHexCtrl()const->IHexCtrl* {
	return m_pHexCtrl;
}

auto CHexDlgTemplMgr::GetComboCurrTemplateFilePath()const->const wchar_t* {
	const auto iIndex = m_WndCmbTempl.GetCurSel();
	if (iIndex == CB_ERR) {
		return nullptr;
	}

	const auto u32FileID = static_cast<std::uint32_t>(m_WndCmbTempl.GetItemData(iIndex));
	const auto it = std::ranges::find(m_vecTemplFiles, u32FileID, &TEMPLFILE::u32FileID);
	return it != m_vecTemplFiles.end() ? it->wstrFilePath.data() : nullptr;
}

auto CHexDlgTemplMgr::GetTemplateFromTree(HTREEITEM hTreeItem)const->PCTEMPLATE {
	if (hTreeItem == nullptr) {
		return nullptr;
	}

	auto hRoot = hTreeItem;
	while (hRoot != nullptr) { //Root node.
		hTreeItem = hRoot;
		hRoot = m_WndTree.GetNextItem(hTreeItem, TVGN_PARENT);
	}

	return reinterpret_cast<PCTEMPLATE>(m_WndTree.GetItemData(hTreeItem));
}

auto CHexDlgTemplMgr::GetTreeItemFromListItem(int iListItem)const->HTREEITEM {
	auto hChildItem = m_WndTree.GetNextItem(m_hTreeCurrParent, TVGN_CHILD);
	for (auto idx = 0; idx < iListItem && hChildItem != nullptr; ++idx) {
		hChildItem = m_WndTree.GetNextSiblingItem(hChildItem);
	}

	return hChildItem;
}

auto CHexDlgTemplMgr::GetTreeSelectedTemplate()const->PCTEMPLATE {
	return GetTemplateFromTree(m_WndTree.GetSelectedItem());
}

auto CHexDlgTemplMgr::GetTreeSelectedTemplateID()const->std::uint64_t {
	const auto pTemplate = GetTreeSelectedTemplate();
	return pTemplate != nullptr ? pTemplate->u64TemplateID : 0ULL;
}

bool CHexDlgTemplMgr::HasTemplateFiles()const {
	return !m_vecTemplFiles.empty();
}

bool CHexDlgTemplMgr::IsHighlight()const {
	return m_WndBtnHighl.IsChecked();
}

bool CHexDlgTemplMgr::IsMinimized()const {
	return m_WndBtnMin.IsChecked();
}

bool CHexDlgTemplMgr::IsNoEsc()const {
	return (m_u64Flags & HEXCTRL_FLAG_DLG_NOESC) != 0;
}

bool CHexDlgTemplMgr::IsShowAsHex()const {
	return m_WndBtnHex.IsChecked();
}

bool CHexDlgTemplMgr::IsSwapEndian()const {
	return m_WndBtnEndian.IsChecked();
}

void CHexDlgTemplMgr::OnBnAddTemplate() {
	const COMDLG_FILTERSPEC arrFilter[] {
		{ .pszName { L"Template files (*.json)" }, .pszSpec { L"*.json" } },
		{ .pszName { L"All files (*.*)" }, .pszSpec { L"*.*" } }
	};
	const auto lmbOnBeforeShow = [](IFileOpenDialog* p, uintptr_t) { p->SetOkButtonLabel(L"Add template(s)"); };
	const GDIUT::OPENFILEDLG ofd { .spnFilter { arrFilter, 2 }, .dwFlags { FOS_FORCEFILESYSTEM | FOS_ALLOWMULTISELECT
		| FOS_DONTADDTORECENT | FOS_PATHMUSTEXIST | FOS_FILEMUSTEXIST }, .pfnOnBeforeDlg { lmbOnBeforeShow } };
	const auto optFiles = GDIUT::OpenFileDlg(ofd);
	if (!optFiles) {
		return;
	}

	for (const auto& wstr : *optFiles) {
		if (!AddTemplateFile(wstr.data())) {
			std::wstring wstrErr = L"Error adding template:\n" + wstr;
			std::wstring_view wsvFileName = wstr;
			wsvFileName = wsvFileName.substr(wsvFileName.find_last_of('\\/') + 1);
			::MessageBoxW(m_Wnd, wstrErr.data(), wsvFileName.data(), MB_ICONERROR);
		}
	}
}

void CHexDlgTemplMgr::OnBnRemoveTemplate() {
	RemoveTemplateFile(GetComboCurrTemplateFilePath());
}

void CHexDlgTemplMgr::OnBnApply() {
	if (!GetHexCtrl()->IsDataSet())
		return;

	const auto wstrOffset = m_WndEditOffset.GetWndText();
	if (wstrOffset.empty()) {
		m_WndEditOffset.SetFocus();
		return;
	}

	const auto optOffset = stn::StrToUInt64(wstrOffset);
	if (!optOffset) {
		m_WndEditOffset.SetFocus();
		return;
	}

	const auto optFlat = GetHexCtrl()->MapVirtualToFlat(*optOffset);
	if (!optFlat) {
		m_WndEditOffset.SetFocus();
		return;
	}

	ApplyTemplate(GetComboCurrTemplateFilePath(), *optFlat);
}

void CHexDlgTemplMgr::OnCancel() {
	if (IsNoEsc()) //Not closing Dialog on Escape key.
		return;

	WMClose();
}

void CHexDlgTemplMgr::OnCheckHex() {
	UpdateStaticText();
	m_ListEx.RedrawWindow();
}

void CHexDlgTemplMgr::OnCheckSwapEndian() {
	m_ListEx.RedrawWindow();
}

void CHexDlgTemplMgr::OnCheckMin() {
	static constexpr int arrIDsToHide[] { IDC_HEXCTRL_TEMPLMGR_STAT_AVAIL, IDC_HEXCTRL_TEMPLMGR_COMBO_TEMPLATES,
		IDC_HEXCTRL_TEMPLMGR_BTN_ADD, IDC_HEXCTRL_TEMPLMGR_BTN_REMOVE,
		IDC_HEXCTRL_TEMPLMGR_STAT_APPLY, IDC_HEXCTRL_TEMPLMGR_EDIT_OFFSET, IDC_HEXCTRL_TEMPLMGR_BTN_APPLY,
		IDC_HEXCTRL_TEMPLMGR_CHK_TT, IDC_HEXCTRL_TEMPLMGR_CHK_HGL, IDC_HEXCTRL_TEMPLMGR_CHK_HEX,
		IDC_HEXCTRL_TEMPLMGR_CHK_SWAP, IDC_HEXCTRL_TEMPLMGR_GRB_TOP };
	static constexpr int arrIDsToMove[] { IDC_HEXCTRL_TEMPLMGR_STAT_OFFSETTXT, IDC_HEXCTRL_TEMPLMGR_STAT_OFFSETNUM,
		IDC_HEXCTRL_TEMPLMGR_STAT_SIZETXT, IDC_HEXCTRL_TEMPLMGR_STAT_SIZENUM };
	static constexpr int arrIDsToResize[] { IDC_HEXCTRL_TEMPLMGR_TREE, IDC_HEXCTRL_TEMPLMGR_LIST };
	const auto fMinimize = IsMinimized();

	//Top Group Box rect.
	const auto iHeightGRB = m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_GRB_TOP).GetClientRect().Height();
	auto hdwp = ::BeginDeferWindowPos(static_cast<int>(std::size(arrIDsToMove) + std::size(arrIDsToResize) + std::size(arrIDsToHide)));
	for (const auto id : arrIDsToHide) { //Hiding.
		hdwp = ::DeferWindowPos(hdwp, m_Wnd.GetDlgItem(id), nullptr, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE
			| (fMinimize ? SWP_HIDEWINDOW : SWP_SHOWWINDOW));
	}

	for (const auto id : arrIDsToMove) { //Moving.
		const auto hWnd = m_Wnd.GetDlgItem(id);
		auto rcWnd = hWnd.GetWindowRect();
		m_Wnd.ScreenToClient(rcWnd);
		const auto iNewPosY = fMinimize ? rcWnd.top - iHeightGRB : rcWnd.top + iHeightGRB;
		hdwp = ::DeferWindowPos(hdwp, hWnd, nullptr, rcWnd.left, iNewPosY, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
	}

	for (const auto id : arrIDsToResize) { //Resizing.
		const auto hWnd = m_Wnd.GetDlgItem(id);
		auto rcWnd = hWnd.GetWindowRect();
		rcWnd.top += fMinimize ? -iHeightGRB : iHeightGRB;
		m_Wnd.ScreenToClient(rcWnd);
		hdwp = ::DeferWindowPos(hdwp, hWnd, nullptr, rcWnd.left, rcWnd.top, rcWnd.Width(),
			rcWnd.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
	}

	m_DynLayout.Enable(false); //Otherwise DynamicLayout won't know that all dynamic windows have changed.
	::EndDeferWindowPos(hdwp);
	m_DynLayout.Enable(true);

	m_WndBtnMin.SetBitmap(fMinimize ? m_hBmpMax : m_hBmpMin); //Set arrow bitmap to the min-max checkbox.
}

auto CHexDlgTemplMgr::OnListExGetColors(HWND hWnd, int iItem, int iSubItem)->std::optional<LISTEX::LISTEXCOLOR> {
	if (iItem < 0 || hWnd != m_ListEx || m_pVecFieldsCurr == nullptr || iItem >= static_cast<int>(m_pVecFieldsCurr->size())) {
		return std::nullopt;
	}

	const auto pTheme = m_ColorTheme.GetTheme();
	const COLORREF clrTextBluish = pTheme != nullptr ? pTheme->clrTMListTypeText : RGB(16, 42, 255);
	const COLORREF clrTextGreenish = pTheme != nullptr ? pTheme->clrTMListCustomTypeText : RGB(0, 110, 0);
	const COLORREF clrBkGreyish = pTheme != nullptr ? pTheme->clrTMListNestedBk : RGB(235, 235, 235);

	const auto& pField = (*m_pVecFieldsCurr)[iItem];
	const auto eType = pField->eType;
	using enum ETemplFieldType;

	//List items with nested structs colored separately with greyish bk.
	if (!pField->vecNested.empty() && iSubItem != COL_COLORS) {
		LISTEX::LISTEXCOLOR clr { .clrBk { clrBkGreyish } };
		if (iSubItem == COL_TYPE) {
			if (eType == type_custom) {
				if (pField->u32CustomTypeID > 0) {
					clr.clrText = clrTextGreenish;
				}
			}
			else if (eType != custom_size) {
				clr.clrText = clrTextBluish;
			}
		}

		return clr;
	}

	switch (iSubItem) {
	case COL_TYPE:
		if (eType != type_custom && eType != custom_size) {
			return LISTEX::LISTEXCOLOR { .clrText { clrTextBluish } };
		}
		break;
	case COL_COLORS:
		return LISTEX::LISTEXCOLOR { .clrBk { pField->clr.clrBk }, .clrText { pField->clr.clrText } };
	default:
		break;
	}

	return std::nullopt;
}

void CHexDlgTemplMgr::OnOK() {
	const auto wndFocus = GDIUT::CWnd::GetFocus();
	//When Enter is pressed anywhere in the dialog, and focus is on the m_ListEx,
	//we simulate pressing Enter in the list by sending WM_KEYDOWN/VK_RETURN to it.
	if (const auto hWndList = m_ListEx.GetHWND(); wndFocus == hWndList) {
		::SendMessageW(hWndList, WM_KEYDOWN, VK_RETURN, 0);
	}
	else if (wndFocus == m_WndEditOffset) { //Focus is on the "Offset" edit-box.
		OnBnApply();
	}
}

void CHexDlgTemplMgr::OnTemplateApplyDisapply(std::uint64_t u64TemplateID, bool fApply) {
	if (!m_Wnd.IsWindow()) //Only if dialog window is created and alive we proceed with its members.
		return;

	const auto pTemplate = m_templates.GetTemplateByID(u64TemplateID);
	if (pTemplate == nullptr)
		return;

	if (fApply) {
		//Tree root node.
		TVINSERTSTRUCTW tvi { .hParent { TVI_ROOT }, .itemex { .mask { TVIF_CHILDREN | TVIF_TEXT | TVIF_PARAM },
			.pszText { LPSTR_TEXTCALLBACK }, .cChildren { static_cast<int>(pTemplate->vecFields.size()) },
			.lParam { reinterpret_cast<LPARAM>(pTemplate) } } }; //Tree root node has PCTEMPLATE in lParam.
		const auto hTreeRootNode = m_WndTree.InsertItem(&tvi);

		const auto lmbFill = [&](const auto& lmbSelf, HTREEITEM hTreeRoot, const VecTemplateField& vecFields)->void {
			for (const auto& pField : vecFields) {
				tvi.hParent = hTreeRoot;
				tvi.itemex.cChildren = static_cast<int>(pField->vecNested.size());
				tvi.itemex.lParam = reinterpret_cast<LPARAM>(pField.get()); //Tree child nodes have PCTEMPLATEFIELD.
				const auto hCurrentRoot = m_WndTree.InsertItem(&tvi);
				if (tvi.itemex.cChildren > 0) {
					lmbSelf(lmbSelf, hCurrentRoot, pField->vecNested);
				}
			}
			};
		lmbFill(lmbFill, hTreeRootNode, pTemplate->vecFields);
	}
	else {
		auto hItem = m_WndTree.GetRootItem();
		while (hItem != nullptr) {
			if (const auto pItemTempl = GetTemplateFromTree(hItem);
				pItemTempl != nullptr && pItemTempl->u64TemplateID == u64TemplateID) {
				if (u64TemplateID == GetTreeSelectedTemplateID()) {
					m_ListEx.SetItemCountEx(0);
					m_ListEx.RedrawWindow();
					m_pVecFieldsCurr = nullptr;
					m_hTreeCurrParent = nullptr;
				}
				m_WndTree.DeleteItem(hItem);
				UpdateStaticText();
				break;
			}

			hItem = m_WndTree.GetNextItem(hItem, TVGN_NEXT); //Get next Root sibling item.
		}
	}
}

void CHexDlgTemplMgr::OnTemplateAddRemove(const TEMPLFILE& tf, bool fAdd, std::wstring_view wsvTemplateName) {
	if (!m_Wnd.IsWindow()) { //Only if dialog window is created and alive we proceed with its members.
		return;
	}

	if (fAdd) {
		std::wstring wstrNameStorage;
		if (wsvTemplateName.empty()) {
			wstrNameStorage = CHexTemplates::JSONGetTemplateNameProperty(tf.wstrFilePath.data());
			if (wstrNameStorage.empty()) {
				return; //No "TemplateName" string property, or incorrect file.
			}
			wsvTemplateName = wstrNameStorage;
		}

		for (auto iIndex = 0; iIndex < m_WndCmbTempl.GetCount(); ++iIndex) { //Check if ID already exists.
			if (static_cast<std::uint32_t>(m_WndCmbTempl.GetItemData(iIndex)) == tf.u32FileID) {
				return; //Already exists in the list.
			}
		}

		const auto iIndex = m_WndCmbTempl.AddString(wsvTemplateName.data());
		m_WndCmbTempl.SetItemData(iIndex, static_cast<DWORD_PTR>(tf.u32FileID));
		m_WndCmbTempl.SetCurSel(iIndex);
		SetDlgButtonsState();
	}
	else {
		//Collect and remove all tree root nodes matching tf.wstrFilePath.
		std::vector<HTREEITEM> vecToRemove;
		auto hItem = m_WndTree.GetRootItem();
		while (hItem != nullptr) {
			const auto pTemplate = GetTemplateFromTree(hItem);
			if (pTemplate != nullptr && pTemplate->wstrFilePath == tf.wstrFilePath) {
				vecToRemove.emplace_back(hItem);
			}
			hItem = m_WndTree.GetNextItem(hItem, TVGN_NEXT); //Get next Root sibling item.
		}

		const auto pSelectedTempl = GetTreeSelectedTemplate();
		const auto fSelectedRemoved = (pSelectedTempl != nullptr && pSelectedTempl->wstrFilePath == tf.wstrFilePath);

		for (const auto item : vecToRemove) {
			m_WndTree.DeleteItem(item);
		}

		//Clear current field pointers after tree deletion so TVN_SELCHANGEDW cannot leave dangling pointers
		//to a template that RemoveTemplateFile is about to destroy.
		if (fSelectedRemoved || m_WndTree.GetRootItem() == nullptr) {
			m_pVecFieldsCurr = nullptr;
			m_hTreeCurrParent = nullptr;
			m_ListEx.SetItemCountEx(0);
			m_ListEx.RedrawWindow();
			UpdateStaticText();
		}

		//Remove combo-box item with matching u32FileID.
		for (auto iIndex = 0; iIndex < m_WndCmbTempl.GetCount(); ++iIndex) {
			if (static_cast<std::uint32_t>(m_WndCmbTempl.GetItemData(iIndex)) == tf.u32FileID) {
				m_WndCmbTempl.DeleteString(iIndex);
				if (m_WndCmbTempl.GetCount() > 0) {
					m_WndCmbTempl.SetCurSel(0);
				}
				break;
			}
		}

		SetDlgButtonsState();
		RedrawHexCtrl();
	}
}

void CHexDlgTemplMgr::PreTranslateComboTempl(MSG* pMsg) {
	if (m_WndCmbTempl.IsNull() || pMsg->hwnd != m_WndCmbTempl || pMsg->message != WM_RBUTTONUP)
		return;

	const auto pwszFilePath = GetComboCurrTemplateFilePath();
	if (pwszFilePath == nullptr)
		return;

	POINT ptCur;
	::GetCursorPos(&ptCur);
	GDIUT::CMenu menu;
	menu.CreatePopupMenu();
	menu.AppendString(static_cast<UINT_PTR>(EMenuID::IDM_COMBOBOX_OPENFILE), L"Open file");
	if (const auto ret = menu.TrackPopupMenu(ptCur.x, ptCur.y, m_Wnd, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_LEFTBUTTON | TPM_RETURNCMD);
		ret == static_cast<UINT_PTR>(EMenuID::IDM_COMBOBOX_OPENFILE)) {
		::ShellExecuteW(nullptr, L"open", pwszFilePath, nullptr, nullptr, SW_SHOWNORMAL);
	}
}

void CHexDlgTemplMgr::RedrawHexCtrl() {
	if (m_pHexCtrl != nullptr && m_pHexCtrl->IsDataSet()) {
		m_pHexCtrl->Redraw();
	}
}

bool CHexDlgTemplMgr::SetDataBool(std::wstring_view wsv, std::uint64_t u64Offset) const {
	if (IsShowAsHex()) {
		if (const auto opt = stn::StrToUInt8(wsv, 16); opt) {
			SetTData(*opt, u64Offset, false);
			return true;
		}
	}
	else {
		bool fToSet;
		if (wsv == L"true") {
			fToSet = true;
		}
		else if (wsv == L"false") {
			fToSet = false;
		}
		else {
			return false;
		}

		SetTData(fToSet, u64Offset, false);
		return true;
	}
	return false;
}

template<ut::TSize1248 T>
bool CHexDlgTemplMgr::SetDataNUMBER(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap)const {
	if (IsShowAsHex()) {
		using UT = //Interpret type as unsigned of the same size.
			std::conditional_t<sizeof(T) == 1, std::uint8_t,
			std::conditional_t<sizeof(T) == 2, std::uint16_t,
			std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>>>;
		if (const auto opt = stn::StrToNum<UT>(wsv, 16); opt) {
			SetTData(*opt, u64Offset, fShouldSwap);
			return true;
		}
	}
	else {
		if (const auto opt = stn::StrToNum<T>(wsv); opt) {
			SetTData(*opt, u64Offset, fShouldSwap);
			return true;
		}
	}
	return false;
}

template<typename T> requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
bool CHexDlgTemplMgr::SetDataTimeT(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap)const {
	if (const auto optTime = ut::StringToTimeT<T>(wsv, m_u32DateFormat); optTime) {
		SetTData(*optTime, u64Offset, fShouldSwap);
		return true;
	}

	return false;
}

bool CHexDlgTemplMgr::SetDataFILETIME(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap)const {
	const auto optFileTime = ut::StringToFileTime(wsv, m_u32DateFormat);
	if (!optFileTime)
		return false;

	const ULARGE_INTEGER uliTime { .LowPart { optFileTime->dwLowDateTime }, .HighPart { optFileTime->dwHighDateTime } };
	SetTData(uliTime.QuadPart, u64Offset, fShouldSwap);
	return true;
}

bool CHexDlgTemplMgr::SetDataSYSTEMTIME(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap)const {
	const auto optSysTime = ut::StringToSystemTime(wsv, m_u32DateFormat);
	if (!optSysTime)
		return false;

	auto st = *optSysTime;
	if (fShouldSwap) {
		st = ut::ByteSwap(st);
	}
	ut::SetIHexTData(*m_pHexCtrl, u64Offset, st);

	return true;
}

bool CHexDlgTemplMgr::SetDataGUID(std::wstring_view wsv, std::uint64_t u64Offset, bool fShouldSwap) const {
	if (wsv.size() != 38) { //{XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}
		return false;
	}

	wchar_t szGuid[39] { };
	std::ranges::copy(wsv, szGuid);

	GUID guid;
	if (::IIDFromString(szGuid, &guid) != S_OK) {
		return false;
	}

	if (fShouldSwap) {
		guid = ut::ByteSwap(guid);
	}
	ut::SetIHexTData(*m_pHexCtrl, u64Offset, guid);

	return true;
}

void CHexDlgTemplMgr::SetDlgButtonsState() {
	const auto fHasTempl = HasTemplateFiles();
	if (const auto btnApply = m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_BTN_APPLY); !btnApply.IsNull()) {
		btnApply.EnableWindow(fHasTempl);
	}
	if (const auto btnRemove = m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_BTN_REMOVE); !btnRemove.IsNull()) {
		btnRemove.EnableWindow(fHasTempl);
	}
	m_WndEditOffset.EnableWindow(fHasTempl);
}

void CHexDlgTemplMgr::SetHexSelByField(PCTEMPLATEFIELD pField) {
	const auto pTemplate = GetTreeSelectedTemplate();
	if (!IsHighlight() || !m_pHexCtrl->IsDataSet() || pField == nullptr || pTemplate == nullptr)
		return;

	constexpr auto u64Max = (std::numeric_limits<std::uint64_t>::max)();
	if (pField->u32Offset > u64Max - pTemplate->u64Offset)
		return;

	const auto u64Offset = pTemplate->u64Offset + pField->u32Offset;
	const auto u64Size = static_cast<std::uint64_t>(pField->u32Size);
	const HEXSPAN hs { .ullOffset { u64Offset }, .ullSize { u64Size } };
	m_pHexCtrl->SetSelection({ &hs, 1 });
	if (!m_pHexCtrl->IsOffsetVisible(u64Offset)) {
		m_pHexCtrl->GoToOffset(u64Offset, -1);
	}
}

template<ut::TSize1248 T>
void CHexDlgTemplMgr::SetTData(T tData, std::uint64_t u64Offset, bool fShouldSwap)const {
	if (fShouldSwap) {
		tData = ut::ByteSwap(tData);
	}

	ut::SetIHexTData(*m_pHexCtrl, u64Offset, tData);
}

void CHexDlgTemplMgr::ShowListDataBool(SpanWchar spnBuf, std::uint8_t u8Data) const {
	if (spnBuf.empty())
		return;

	const auto res = IsShowAsHex() ? std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"0x{:02X}", u8Data)
		: std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", static_cast<bool>(u8Data));
	*res.out = L'\0';
}

template<ut::TSize1248 T>
void CHexDlgTemplMgr::ShowListDataNUMBER(SpanWchar spnBuf, T tData, bool fShouldSwap)const {
	if (spnBuf.empty())
		return;

	if (fShouldSwap) {
		tData = ut::ByteSwap(tData);
	}

	if (IsShowAsHex()) {
		//Unsigned type in case of float or double.
		using UTF = std::conditional_t<std::is_same_v<T, float>, std::uint32_t, std::uint64_t>;
		//Unsigned type in case of Integral or float/double.
		using UT = typename std::conditional_t<std::is_integral_v<T>, std::make_unsigned<T>, std::type_identity<UTF>>::type;
		UT utData;
		if constexpr (std::is_same_v<T, float>) {
			utData = std::bit_cast<std::uint32_t>(tData);
		}
		else if constexpr (std::is_same_v<T, double>) {
			utData = std::bit_cast<std::uint64_t>(tData);
		}
		else {
			utData = tData;
		}

		std::format_to_n_result<wchar_t*> res { };
		switch (sizeof(T)) {
		case 1:
			res = std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"0x{:02X}", utData);
			break;
		case 2:
			res = std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"0x{:04X}", utData);
			break;
		case 4:
			res = std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"0x{:08X}", utData);
			break;
		case 8:
			res = std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"0x{:016X}", utData);
			break;
		}
		*res.out = L'\0';
	}
	else {
		*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", tData).out = L'\0';
	}
}

template<typename T> requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
void CHexDlgTemplMgr::ShowListDataTimeT(SpanWchar spnBuf, T tTime, bool fShouldSwap)const {
	if (spnBuf.empty())
		return;

	if (fShouldSwap) {
		tTime = ut::ByteSwap(tTime);
	}

	*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", ut::TimeTToString(tTime, m_u32DateFormat, m_wchDateSepar)).out = L'\0';
}

void CHexDlgTemplMgr::ShowListDataFILETIME(SpanWchar spnBuf, FILETIME ft, bool fShouldSwap)const {
	if (spnBuf.empty())
		return;

	if (fShouldSwap) {
		ft = ut::ByteSwap(ft);
	}

	*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", ut::FileTimeToString(ft, m_u32DateFormat, m_wchDateSepar)).out = L'\0';
}

void CHexDlgTemplMgr::ShowListDataSYSTEMTIME(SpanWchar spnBuf, SYSTEMTIME st, bool fShouldSwap)const {
	if (spnBuf.empty())
		return;

	if (fShouldSwap) {
		st = ut::ByteSwap(st);
	}

	*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", ut::SystemTimeToString(st, m_u32DateFormat, m_wchDateSepar)).out = L'\0';
}

void CHexDlgTemplMgr::ShowListDataGUID(SpanWchar spnBuf, GUID guid, bool fShouldSwap)const {
	if (spnBuf.empty())
		return;

	if (fShouldSwap) {
		guid = ut::ByteSwap(guid);
	}

	*std::format_to_n(spnBuf.data(), spnBuf.size() - 1,
		L"{{{:08X}-{:04X}-{:04X}-{:02X}{:02X}-{:02X}{:02X}{:02X}{:02X}{:02X}{:02X}}}",
		guid.Data1, guid.Data2, guid.Data3, guid.Data4[0], guid.Data4[1], guid.Data4[2],
		guid.Data4[3], guid.Data4[4], guid.Data4[5], guid.Data4[6], guid.Data4[7]).out = L'\0';
}

void CHexDlgTemplMgr::UpdateDateTimeFormat() {
	const auto [dwFormat, wchSepar] = GetHexCtrl()->GetDateInfo();
	m_u32DateFormat = dwFormat;
	m_wchDateSepar = wchSepar;
	m_ListEx.RedrawWindow();
}

void CHexDlgTemplMgr::UpdateEditBoxOffsetToCurrHexCaret() {
	if (const auto pHex = GetHexCtrl(); pHex != nullptr && pHex->IsCreated() && pHex->IsDataSet()) {
		const auto u64Flat = pHex->GetCaretPos();
		const auto u64Offset = pHex->MapFlatToVirtual(u64Flat).value_or(u64Flat);
		const auto wstr = std::format(L"0x{:X}", u64Offset);
		m_WndEditOffset.SetWndText(wstr);
	}
}

void CHexDlgTemplMgr::UpdateStaticText() {
	std::wstring wstrOffset;
	std::wstring wstrSize;
	const auto pTemplate = GetTreeSelectedTemplate();

	if (pTemplate != nullptr && GetHexCtrl()->IsDataSet()) { //If pTemplate == nullptr set empty text.
		const auto u64Offset = GetHexCtrl()->MapFlatToVirtual(pTemplate->u64Offset).value_or(pTemplate->u64Offset); //Show virtual offset.
		if (IsShowAsHex()) {
			wstrOffset = std::format(L"0x{:X}", u64Offset);
			wstrSize = std::format(L"0x{:X}", pTemplate->u32SizeTotal);
		}
		else {
			wstrOffset = std::format(L"{}", u64Offset);
			wstrSize = std::format(L"{}", pTemplate->u32SizeTotal);
		}
	}

	m_WndStatOffset.SetWndText(wstrOffset);
	m_WndStatSize.SetWndText(wstrSize);
}

auto CHexDlgTemplMgr::WMActivate(const MSG& msg)->INT_PTR {
	if (const auto pHex = GetHexCtrl();
		pHex != nullptr && pHex->IsCreated() && pHex->IsDataSet() && LOWORD(msg.wParam) == WA_ACTIVE) {
		UpdateDateTimeFormat();
	}

	return 0;
}

auto CHexDlgTemplMgr::WMClose()->INT_PTR {
	ShowWindow(SW_HIDE);
	return TRUE;
}

auto CHexDlgTemplMgr::WMCommand(const MSG& msg)->INT_PTR {
	const auto uCtrlID = LOWORD(msg.wParam); //Control ID or menu ID.
	const auto uCode = HIWORD(msg.wParam);   //Control code, zero for menu.
	const auto hWndCtrl = reinterpret_cast<HWND>(msg.lParam); //Control HWND, zero for menu.

	//IDOK and IDCANCEL don't have HWND in lParam, if send as result of
	//IsDialogMessage and no button with such ID presents in the dialog.
	if (hWndCtrl != nullptr || uCtrlID == IDOK || uCtrlID == IDCANCEL) { //Notifications from controls.
		if (uCode != BN_CLICKED) {
			return FALSE;
		}
		switch (uCtrlID) {
		case IDOK: OnOK(); break;
		case IDCANCEL: OnCancel(); break;
		case IDC_HEXCTRL_TEMPLMGR_BTN_APPLY: OnBnApply(); break;
		case IDC_HEXCTRL_TEMPLMGR_BTN_ADD: OnBnAddTemplate(); break;
		case IDC_HEXCTRL_TEMPLMGR_BTN_REMOVE: OnBnRemoveTemplate(); break;
		case IDC_HEXCTRL_TEMPLMGR_CHK_HEX: OnCheckHex(); break;
		case IDC_HEXCTRL_TEMPLMGR_CHK_SWAP: OnCheckSwapEndian(); break;
		case IDC_HEXCTRL_TEMPLMGR_CHK_MIN: OnCheckMin(); break;
		default: return FALSE;
		}
	}
	else { //Notifications from menus.
		using enum EMenuID;
		switch (static_cast<EMenuID>(uCtrlID)) {
		case IDM_TREE_RNDCOLORS:
			m_templates.RandomizeTemplateColors(GetTreeSelectedTemplateID());
			m_ListEx.RedrawWindow();
			RedrawHexCtrl();
			break;
		case IDM_TREE_DISAPPLY:
			DisapplyByID(GetTreeSelectedTemplateID());
			break;
		case IDM_TREE_DISAPPLYALL:
			DisapplyAll();
			break;
		case IDM_LIST_HDR_TYPE:
		case IDM_LIST_HDR_NAME:
		case IDM_LIST_HDR_OFFSET:
		case IDM_LIST_HDR_SIZE:
		case IDM_LIST_HDR_DATA:
		case IDM_LIST_HDR_ENDIANNESS:
		case IDM_LIST_HDR_DESCRIPTION:
		case IDM_LIST_HDR_COLORS:
		{
			const auto fChecked = m_MenuListHdr.IsItemChecked(uCtrlID);
			m_ListEx.HideColumn(uCtrlID - static_cast<int>(IDM_LIST_HDR_TYPE), fChecked);
			m_MenuListHdr.SetItemCheck(uCtrlID, !fChecked);
		}
		break;
		default: return FALSE;
		}
	}

	return TRUE;
}

auto CHexDlgTemplMgr::WMCtlColorStatic(const MSG& msg)->INT_PTR {
	if (const auto hWndFrom = reinterpret_cast<HWND>(msg.lParam); hWndFrom == m_WndStatOffset
		|| hWndFrom == m_WndStatSize) {
		const auto hDC = reinterpret_cast<HDC>(msg.wParam);
		::SetTextColor(hDC, RGB(0, 50, 250));
		::SetBkColor(hDC, ::GetSysColor(COLOR_3DFACE));
		return reinterpret_cast<INT_PTR>(::GetSysColorBrush(COLOR_3DFACE));
	}

	return FALSE; //Default handler.
}

auto CHexDlgTemplMgr::WMDestroy()->INT_PTR {
	m_MenuTree.DestroyMenu();
	m_MenuListHdr.DestroyMenu();
	m_pVecFieldsCurr = nullptr;
	m_hTreeCurrParent = nullptr;
	m_u64Flags = { };
	m_DynLayout.Uninitialize();
	m_ColorTheme.Release();
	m_Wnd.Detach();
	::DeleteObject(m_hBmpMin);
	::DeleteObject(m_hBmpMax);

	return TRUE;
}

auto CHexDlgTemplMgr::WMDPIChanged([[maybe_unused]] const MSG& msg)->INT_PTR {
	CreateArrows();
	if (const auto iWidth = m_Wnd.GetClientRect().Width(); iWidth > 110) {
		m_SplitVert.SetEdges(100, iWidth - 10);
	}
	m_DynLayout.Enable(true);

	return 0;
}

auto CHexDlgTemplMgr::WMGetDPIScaledSize([[maybe_unused]] const MSG& msg)->INT_PTR {
	//This message is sent to top-level windows with a DPI_AWARENESS_CONTEXT
	//of Per Monitor v2 before a WM_DPICHANGED message is sent.
	//We use it to temporarily disable all dynamic layout resizes,
	//to re-enable it later in the WM_DPICHANGED handler.

	m_DynLayout.Enable(false);
	return 0;
}

auto CHexDlgTemplMgr::WMInitDialog(const MSG& msg)->INT_PTR {
	m_Wnd.Attach(msg.hwnd);
	m_WndStatOffset.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_STAT_OFFSETNUM));
	m_WndStatSize.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_STAT_SIZENUM));
	m_WndEditOffset.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_EDIT_OFFSET));
	m_WndBtnTT.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_CHK_TT));
	m_WndBtnMin.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_CHK_MIN));
	m_WndBtnHighl.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_CHK_HGL));
	m_WndBtnHex.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_CHK_HEX));
	m_WndBtnEndian.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_CHK_SWAP));
	m_WndCmbTempl.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_COMBO_TEMPLATES));
	m_WndTree.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_TEMPLMGR_TREE));

	m_ListEx.Create({ .hWndParent { m_Wnd }, .pVirtual { this }, .uID { IDC_HEXCTRL_TEMPLMGR_LIST }, .flSizeFontList { 10.F },
		.flSizeFontHdr { 10.F }, .fDialogCtrl { true }, .fLinks { true } });
	m_ListEx.SetExtendedStyle(LVS_EX_HEADERDRAGDROP | LVS_EX_FULLROWSELECT);
	const auto flDPIScale = GDIUT::GetDPIScaleForHWND(m_ListEx);
	m_ListEx.InsertColumn(COL_TYPE, L"Type", LVCFMT_LEFT, std::lround(85 * flDPIScale));
	m_ListEx.InsertColumn(COL_NAME, L"Name", LVCFMT_LEFT, std::lround(200 * flDPIScale));
	m_ListEx.InsertColumn(COL_OFFSET, L"Offset", LVCFMT_LEFT, std::lround(50 * flDPIScale));
	m_ListEx.InsertColumn(COL_SIZE, L"Size", LVCFMT_LEFT, std::lround(50 * flDPIScale));
	m_ListEx.InsertColumn(COL_DATA, L"Data", LVCFMT_LEFT, std::lround(120 * flDPIScale), -1, LVCFMT_LEFT, true);
	m_ListEx.InsertColumn(COL_ENDIAN, L"Endianness", LVCFMT_CENTER, std::lround(75 * flDPIScale), -1, LVCFMT_CENTER);
	m_ListEx.InsertColumn(COL_DESCR, L"Description", LVCFMT_LEFT, std::lround(100 * flDPIScale), -1, LVCFMT_LEFT, true);
	m_ListEx.InsertColumn(COL_COLORS, L"Colors", LVCFMT_LEFT, std::lround(57 * flDPIScale));

	using enum EMenuID;
	m_MenuListHdr.CreatePopupMenu();

	for (const auto& [eID, pwszText] : {
		std::pair { IDM_LIST_HDR_TYPE, L"Type" }, { IDM_LIST_HDR_NAME, L"Name" },
		{ IDM_LIST_HDR_OFFSET, L"Offset" }, { IDM_LIST_HDR_SIZE, L"Size" },
		{ IDM_LIST_HDR_DATA, L"Data" }, { IDM_LIST_HDR_ENDIANNESS, L"Endianness" },
		{ IDM_LIST_HDR_DESCRIPTION, L"Description" }, { IDM_LIST_HDR_COLORS, L"Colors" } }) {
		m_MenuListHdr.AppendString(static_cast<UINT_PTR>(eID), pwszText);
		m_MenuListHdr.SetItemCheck(static_cast<UINT>(eID), true);
	}

	m_MenuTree.CreatePopupMenu();
	m_MenuTree.AppendString(static_cast<UINT_PTR>(IDM_TREE_RNDCOLORS), L"Randomize colors");
	m_MenuTree.AppendString(static_cast<UINT_PTR>(IDM_TREE_DISAPPLY), L"Disapply template");
	m_MenuTree.AppendSepar();
	m_MenuTree.AppendString(static_cast<UINT_PTR>(IDM_TREE_DISAPPLYALL), L"Disapply all");

	m_WndBtnTT.SetCheck(true);
	m_WndBtnHighl.SetCheck(false);
	m_WndBtnHex.SetCheck(false);

	m_SplitVert.Initialize(m_Wnd, m_ListEx, GDIUT::CSplitter::EAnchorSide::SIDE_LEFT, 10, IDC_HEXCTRL_TEMPLMGR_SPLITTER);
	m_SplitVert.AddItem(m_WndTree, true);
	m_SplitVert.SetEdges(100, m_Wnd.GetClientRect().Width() - 10);

	m_DynLayout.Initialize(m_Wnd);
	m_DynLayout.AddItem(IDC_HEXCTRL_TEMPLMGR_LIST, GDIUT::CDynLayout::MoveNone(), GDIUT::CDynLayout::SizeHorzAndVert(100, 100));
	m_DynLayout.AddItem(IDC_HEXCTRL_TEMPLMGR_TREE, GDIUT::CDynLayout::MoveNone(), GDIUT::CDynLayout::SizeVert(100));
	m_DynLayout.AddItem(IDC_HEXCTRL_TEMPLMGR_GRB_TOP, GDIUT::CDynLayout::MoveNone(), GDIUT::CDynLayout::SizeHorz(100));
	m_DynLayout.AddItem(IDC_HEXCTRL_TEMPLMGR_CHK_MIN, GDIUT::CDynLayout::MoveHorz(100), GDIUT::CDynLayout::SizeNone());
	m_DynLayout.Enable(true);

	::SetWindowSubclass(m_WndTree, TreeSubclassProc, reinterpret_cast<UINT_PTR>(this), 0);
	SetDlgButtonsState();

	for (const auto& tf : m_vecTemplFiles) {
		OnTemplateAddRemove(tf, true);
	}

	CreateArrows();
	UpdateDateTimeFormat();
	UpdateEditBoxOffsetToCurrHexCaret();

	if (const auto pTheme = m_ColorTheme.GetTheme(); pTheme != nullptr) {
		SetColorTheme(pTheme);
	}

	return TRUE;
}

auto CHexDlgTemplMgr::WMMouseActivate([[maybe_unused]] const MSG& msg)->INT_PTR {
	if (const auto pHex = GetHexCtrl(); pHex != nullptr && pHex->IsCreated() && pHex->IsDataSet()) {
		UpdateDateTimeFormat();
		UpdateEditBoxOffsetToCurrHexCaret();
	}

	return MA_ACTIVATE;
}

auto CHexDlgTemplMgr::WMNotify(const MSG& msg)->INT_PTR {
	const auto pNMHDR = reinterpret_cast<NMHDR*>(msg.lParam);
	switch (pNMHDR->idFrom) {
	case IDC_HEXCTRL_TEMPLMGR_SPLITTER:
		WMNotifySplitter(pNMHDR);
		return TRUE;
	case IDC_HEXCTRL_TEMPLMGR_LIST:
		switch (pNMHDR->code) {
		case LVN_GETDISPINFOW: WMNotifyListGetDispInfo(pNMHDR); break;
		case LVN_ITEMCHANGED: WMNotifyListItemChanged(pNMHDR); break;
		case NM_DBLCLK: WMNotifyListDblClick(pNMHDR); break;
		case NM_RETURN: WMNotifyListEnterPressed(pNMHDR); break;
		case LISTEX::LISTEX_MSG_EDITBEGIN: WMNotifyListEditBegin(pNMHDR); break;
		case LISTEX::LISTEX_MSG_HDRRBTNUP: WMNotifyListHdrRClick(pNMHDR); break;
		case LISTEX::LISTEX_MSG_LINKCLICK: WMNotifyListLinkClick(pNMHDR); break;
		case LISTEX::LISTEX_MSG_SETDATA: WMNotifyListSetData(pNMHDR); break;
		default: break;
		}
		return TRUE;
	case IDC_HEXCTRL_TEMPLMGR_TREE:
		switch (pNMHDR->code) {
		case NM_CLICK: WMNotifyTreeLClick(pNMHDR); break;
		case NM_RCLICK: WMNotifyTreeRClick(pNMHDR); break;
		case TVN_GETDISPINFOW: WMNotifyTreeGetDispInfo(pNMHDR); break;
		case TVN_SELCHANGEDW: WMNotifyTreeItemChanged(pNMHDR); break;
		default: break;
		}
		return TRUE;
	default:
		return FALSE;
	}
}

void CHexDlgTemplMgr::WMNotifyListDblClick(NMHDR* pNMHDR) {
	const auto pNMI = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	const auto iItem = pNMI->iItem;
	if (iItem < 0 || m_pVecFieldsCurr == nullptr || iItem >= static_cast<int>(m_pVecFieldsCurr->size()))
		return;

	const auto& vec = *m_pVecFieldsCurr;
	if (vec[iItem]->vecNested.empty())
		return;

	m_fListGuardEvent = true; //To prevent nasty OnListItemChanged to fire after this method ends.
	m_pVecFieldsCurr = &vec[iItem]->vecNested;

	const auto hItem = GetTreeItemFromListItem(iItem);
	m_hTreeCurrParent = hItem;
	m_WndTree.Expand(hItem, TVE_EXPAND);

	m_ListEx.SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED); //Deselect all items.
	m_ListEx.SetItemCountEx(static_cast<int>(m_pVecFieldsCurr->size()));
	m_ListEx.RedrawWindow();
	m_fListGuardEvent = false;
}

void CHexDlgTemplMgr::WMNotifyListEditBegin(NMHDR* pNMHDR) {
	const auto pLDI = reinterpret_cast<LISTEX::PLISTEXDATAINFO>(pNMHDR);
	if (pLDI->iSubItem == COL_DESCR) { //Allow editing a description at any field.
		pLDI->fAllowEdit = true;
		return;
	}

	if (pLDI->iItem < 0 || m_pVecFieldsCurr == nullptr || pLDI->iItem >= static_cast<int>(m_pVecFieldsCurr->size()))
		return;

	const auto& pField = (*m_pVecFieldsCurr)[pLDI->iItem];
	if (!pField->vecNested.empty() || (pField->eType == ETemplFieldType::custom_size
		&& pField->u32Size != 1 && pField->u32Size != 2 && pField->u32Size != 4 && pField->u32Size != 8)) {
		pLDI->fAllowEdit = false; //Do not show an edit-box if clicked on nested fields.
	}
}

void CHexDlgTemplMgr::WMNotifyListEnterPressed([[maybe_unused]] NMHDR* pNMHDR) {
	const auto uSelected = m_ListEx.GetSelectedCount();
	if (uSelected != 1)
		return;

	//Simulate DblClick in List with Enter key.
	NMITEMACTIVATE nmii { .iItem = m_ListEx.GetSelectionMark() };
	WMNotifyListDblClick(&nmii.hdr);
}

void CHexDlgTemplMgr::WMNotifyListGetDispInfo(NMHDR* pNMHDR) {
	const auto pNMDI = reinterpret_cast<NMLVDISPINFOW*>(pNMHDR);
	const auto pItem = &pNMDI->item;
	if ((pItem->mask & LVIF_TEXT) == 0 || pItem->cchTextMax <= 0 || pItem->iItem < 0
		|| m_pVecFieldsCurr == nullptr || pItem->iItem >= static_cast<int>(m_pVecFieldsCurr->size())) {
		return;
	}

	const auto pTemplateCurr = GetTreeSelectedTemplate();
	if (pTemplateCurr == nullptr) {
		return;
	}

	const SpanWchar spnBuf { pItem->pszText, static_cast<std::size_t>(pItem->cchTextMax) };
	const auto& pField = (*m_pVecFieldsCurr)[pItem->iItem];
	const auto fShouldSwap = pField->fBigEndian == !IsSwapEndian();
	using enum ETemplFieldType;

	//ETemplFieldType converter to actual wstring for the list.
	//Hex representation is only available for integral and floating types.
	//All Times and GUID types are always shown in human-readable format, aligned with the Data Interpreter.
	static const std::unordered_map<ETemplFieldType, std::wstring_view> umapETypeToWstr {
		{ custom_size, L"custom size" }, { type_custom, L"custom type" },
		{ type_bool, L"bool" }, { type_int8, L"int8" }, { type_uint8, L"uint8" },
		{ type_int16, L"int16" }, { type_uint16, L"uint16" }, { type_int32, L"int32" },
		{ type_uint32, L"uint32" }, { type_int64, L"int64" }, { type_uint64, L"uint64" },
		{ type_float, L"float" }, { type_double, L"double" }, { type_time32, L"time32_t" },
		{ type_time64, L"time64_t" }, { type_filetime, L"FILETIME" }, { type_systemtime, L"SYSTEMTIME" },
		{ type_guid, L"GUID" }
	};

	const auto lmbFormatNum = [&spnBuf, fHex = IsShowAsHex()](auto val) {
		const auto res = fHex ? std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"0x{:X}", val)
			: std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", val);
		*res.out = L'\0'; };

	switch (pItem->iSubItem) {
	case COL_TYPE: {
		std::wstring_view wsvType = umapETypeToWstr.at(pField->eType);
		if (pField->eType == type_custom) {
			const auto& vecCT = pTemplateCurr->vecCustomType;
			if (const auto it = std::ranges::find(vecCT, pField->u32CustomTypeID, &TEMPLATECT::u32TypeID); it != vecCT.end()) {
				wsvType = it->wstrTypeName;
			}
		}
		*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", wsvType).out = L'\0';
		break;
	}
	case COL_NAME: {
		//Do not put a <link=...> tag to the array root entry, only to elements of the array.
		if (pField->pJump == nullptr || (pField->pJump != nullptr && !pField->vecNested.empty())) {
			*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", pField->wstrName).out = L'\0';
		}
		else {
			*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"<link=\"\">{}</link>", pField->wstrName).out = L'\0';
		}
		break;
	}
	case COL_OFFSET:
		lmbFormatNum(pField->u32Offset);
		break;
	case COL_SIZE:
		lmbFormatNum(pField->u32Size);
		break;
	case COL_DATA: {
		if (!m_pHexCtrl->IsDataSet() || !pField->vecNested.empty()) {
			break; //Doing nothing (no data fetch) if data isn't set.
		}

		//Overflow-safe bounds check for both the template and the specific field.
		const auto u64DataSize = m_pHexCtrl->GetDataSize();
		if (pTemplateCurr->u64Offset > u64DataSize
			|| (u64DataSize - pTemplateCurr->u64Offset) < pTemplateCurr->u32SizeTotal) {
			break;
		}

		const auto u64Offset = pTemplateCurr->u64Offset + pField->u32Offset;
		if (u64Offset > u64DataSize || (u64DataSize - u64Offset) < pField->u32Size) {
			break;
		}

		const auto eType = pField->eType;
		switch (eType) {
		case custom_size: //If field of a custom size we cycling through the size field.
			switch (pField->u32Size) {
			case 1: {
				const auto bData = ut::GetIHexTData<std::uint8_t>(*m_pHexCtrl, u64Offset);
				lmbFormatNum(bData);
				break;
			}
			case 2: {
				auto u16Data = ut::GetIHexTData<std::uint16_t>(*m_pHexCtrl, u64Offset);
				if (fShouldSwap) {
					u16Data = ut::ByteSwap(u16Data);
				}
				lmbFormatNum(u16Data);
				break;
			}
			case 4: {
				auto u32Data = ut::GetIHexTData<std::uint32_t>(*m_pHexCtrl, u64Offset);
				if (fShouldSwap) {
					u32Data = ut::ByteSwap(u32Data);
				}
				lmbFormatNum(u32Data);
				break;
			}
			case 8: {
				auto u64Data = ut::GetIHexTData<std::uint64_t>(*m_pHexCtrl, u64Offset);
				if (fShouldSwap) {
					u64Data = ut::ByteSwap(u64Data);
				}
				lmbFormatNum(u64Data);
				break;
			}
			default:
				break;
			}
			break;
		case type_bool:
			ShowListDataBool(spnBuf, ut::GetIHexTData<std::uint8_t>(*m_pHexCtrl, u64Offset));
			break;
		case type_int8:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<std::int8_t>(*m_pHexCtrl, u64Offset), false);
			break;
		case type_uint8:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<std::uint8_t>(*m_pHexCtrl, u64Offset), false);
			break;
		case type_int16:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<std::int16_t>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_uint16:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<std::uint16_t>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_int32:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<std::int32_t>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_uint32:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<std::uint32_t>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_int64:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<std::int64_t>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_uint64:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<std::uint64_t>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_float:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<float>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_double:
			ShowListDataNUMBER(spnBuf, ut::GetIHexTData<double>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_time32:
			ShowListDataTimeT(spnBuf, ut::GetIHexTData<__time32_t>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_time64:
			ShowListDataTimeT(spnBuf, ut::GetIHexTData<__time64_t>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_filetime:
			ShowListDataFILETIME(spnBuf, ut::GetIHexTData<FILETIME>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_systemtime:
			ShowListDataSYSTEMTIME(spnBuf, ut::GetIHexTData<SYSTEMTIME>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		case type_guid:
			ShowListDataGUID(spnBuf, ut::GetIHexTData<GUID>(*m_pHexCtrl, u64Offset), fShouldSwap);
			break;
		default:
			break;
		}
		break;
	}
	case COL_ENDIAN: {
		*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", fShouldSwap ? L"big" : L"little").out = L'\0';
		break;
	}
	case COL_DESCR: {
		*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"{}", pField->wstrDescr).out = L'\0';
		break;
	}
	case COL_COLORS: {
		*std::format_to_n(spnBuf.data(), spnBuf.size() - 1, L"#Text").out = L'\0';
		break;
	}
	default:
		break;
	}
}

void CHexDlgTemplMgr::WMNotifyListHdrRClick([[maybe_unused]] NMHDR* pNMHDR) {
	POINT ptCur;
	::GetCursorPos(&ptCur);
	m_MenuListHdr.TrackPopupMenu(ptCur.x, ptCur.y, m_Wnd);
}

void CHexDlgTemplMgr::WMNotifyListItemChanged(NMHDR* pNMHDR) {
	const auto pLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	if ((pLV->uChanged & LVIF_STATE) == 0 || (pLV->uNewState & LVIS_SELECTED) == 0)
		return;

	const auto iItem = pLV->iItem;
	if (iItem < 0 || m_fListGuardEvent)
		return;

	m_WndTree.SelectItem(GetTreeItemFromListItem(iItem));
}

void CHexDlgTemplMgr::WMNotifyListLinkClick(NMHDR* pNMHDR) {
	const auto pLLI = reinterpret_cast<LISTEX::PLISTEXLINKINFO>(pNMHDR);
	if (pLLI->iItem < 0 || m_pVecFieldsCurr == nullptr || pLLI->iItem >= static_cast<int>(m_pVecFieldsCurr->size()))
		return;

	const auto& pField = (*m_pVecFieldsCurr)[pLLI->iItem];
	const auto pTemplate = GetTreeSelectedTemplate();
	if (pField->pJump == nullptr || pTemplate == nullptr || !m_pHexCtrl->IsDataSet())
		return;

	const auto& jump = pField->pJump;
	const auto u64HexDataSize = m_pHexCtrl->GetDataSize();
	if (pField->u32Offset > (std::numeric_limits<std::uint64_t>::max)() - pTemplate->u64Offset) {
		return;
	}

	const auto u64FieldOffset = pTemplate->u64Offset + pField->u32Offset;
	const auto fShouldSwap = pField->fBigEndian == !IsSwapEndian();
	const auto lmbReadJumpVal = [&](int iByteSize)->std::optional<std::uint64_t> {
		if (iByteSize <= 0 || u64FieldOffset > u64HexDataSize
			|| (u64HexDataSize - u64FieldOffset) < static_cast<std::uint64_t>(iByteSize)) {
			return std::nullopt;
		}
		switch (iByteSize) {
		case 1:
			return ut::GetIHexTData<std::uint8_t>(*m_pHexCtrl, u64FieldOffset);
		case 2: {
			const auto u16 = ut::GetIHexTData<std::uint16_t>(*m_pHexCtrl, u64FieldOffset);
			return fShouldSwap ? ut::ByteSwap(u16) : u16;
		}
		case 4: {
			const auto u32 = ut::GetIHexTData<std::uint32_t>(*m_pHexCtrl, u64FieldOffset);
			return fShouldSwap ? ut::ByteSwap(u32) : u32;
		}
		case 8: {
			const auto u64 = ut::GetIHexTData<std::uint64_t>(*m_pHexCtrl, u64FieldOffset);
			return fShouldSwap ? ut::ByteSwap(u64) : u64;
		}
		default:
			return std::nullopt;
		}
		};

	std::optional<std::uint64_t> optFieldData;
	using enum ETemplFieldType;
	switch (pField->eType) {
	case custom_size:
		optFieldData = lmbReadJumpVal(pField->u32Size);
		break;
	case type_int8:
	case type_uint8:
		optFieldData = lmbReadJumpVal(1);
		break;
	case type_int16:
	case type_uint16:
		optFieldData = lmbReadJumpVal(2);
		break;
	case type_int32:
	case type_uint32:
		optFieldData = lmbReadJumpVal(4);
		break;
	case type_int64:
	case type_uint64:
		optFieldData = lmbReadJumpVal(8);
		break;
	default:
		break;
	}

	if (!optFieldData) {
		return;
	}

	if (jump->u32Units > 0 && *optFieldData > ((std::numeric_limits<std::uint64_t>::max)() / jump->u32Units)) {
		return;
	}

	const auto u64FieldData = *optFieldData * jump->u32Units;
	const auto pHex = GetHexCtrl();
	constexpr auto u64Max = (std::numeric_limits<std::uint64_t>::max)();
	std::uint64_t u64OffsetToJump { u64Max }; //Max value as a sentinel.
	using enum ETemplJumpDirection;
	using enum ETemplJumpAnchor;
	switch (jump->eAnchor) {
	case DATA_START:
		if (jump->eDirection == JUMP_FORWARD) {
			u64OffsetToJump = u64FieldData;
		}
		else {
			ut::DBG_REPORT(L"Jump backward from the data beginnig attempted.");
		}
		break;
	case DATA_END:
		if (jump->eDirection == JUMP_FORWARD) {
			ut::DBG_REPORT(L"Jump forward from the data end attempted.");
		}
		else {
			if (u64FieldData < u64HexDataSize) {
				u64OffsetToJump = u64HexDataSize - u64FieldData - 1; //Last offset is always one smaller than data size.
			}
		}
		break;
	case FIELD_THIS:
		if (jump->eDirection == JUMP_FORWARD) {
			if (u64FieldData <= u64Max - u64FieldOffset) {
				u64OffsetToJump = u64FieldOffset + u64FieldData;
			}
		}
		else {
			if (u64FieldOffset >= u64FieldData) {
				u64OffsetToJump = u64FieldOffset - u64FieldData;
			}
		}
		break;
	case FIELD_FIRST: {
		if ((*m_pVecFieldsCurr)[0]->u32Offset <= u64Max - pTemplate->u64Offset) {
			const auto u64FirstFieldOffset = pTemplate->u64Offset + (*m_pVecFieldsCurr)[0]->u32Offset;
			if (jump->eDirection == JUMP_FORWARD) {
				if (u64FieldData <= u64Max - u64FirstFieldOffset) {
					u64OffsetToJump = u64FirstFieldOffset + u64FieldData;
				}
			}
			else {
				if (u64FirstFieldOffset >= u64FieldData) {
					u64OffsetToJump = u64FirstFieldOffset - u64FieldData;
				}
			}
		}
		break;
	}
	case OFFSET_CUSTOM:
		if (jump->eDirection == JUMP_FORWARD) {
			if (u64FieldData <= u64Max - jump->u64Anchor) {
				u64OffsetToJump = jump->u64Anchor + u64FieldData;
			}
		}
		else {
			if (jump->u64Anchor >= u64FieldData) {
				u64OffsetToJump = jump->u64Anchor - u64FieldData;
			}
		}
		break;
	default:
		break;
	}

	if (u64OffsetToJump < u64HexDataSize) {
		pHex->GoToOffset(u64OffsetToJump);
		pHex->SetCaretPos(u64OffsetToJump, true);
		UpdateEditBoxOffsetToCurrHexCaret();
	}
}

void CHexDlgTemplMgr::WMNotifyListSetData(NMHDR* pNMHDR) {
	const auto pLDI = reinterpret_cast<LISTEX::PLISTEXDATAINFO>(pNMHDR);
	if (pLDI->iItem < 0 || m_pVecFieldsCurr == nullptr || pLDI->iItem >= static_cast<int>(m_pVecFieldsCurr->size())) {
		return;
	}

	const auto wsvData = pLDI->wstrData;
	const auto& pField = (*m_pVecFieldsCurr)[pLDI->iItem];

	if (pLDI->iSubItem == COL_DATA) {
		const auto pTemplate = GetTreeSelectedTemplate();
		if (!m_pHexCtrl->IsDataSet() || pTemplate == nullptr) {
			return;
		}

		if (pField->u32Offset > (std::numeric_limits<std::uint64_t>::max)() - pTemplate->u64Offset) {
			return;
		}

		const auto u64Offset = pTemplate->u64Offset + pField->u32Offset;
		const auto u64DataSize = m_pHexCtrl->GetDataSize();
		if (!m_pHexCtrl->IsMutable() || u64Offset > u64DataSize || (u64DataSize - u64Offset) < pField->u32Size) {
			return;
		}

		const auto fShouldSwap = pField->fBigEndian == !IsSwapEndian();

		bool fSetRet { };
		using enum ETemplFieldType;
		switch (pField->eType) {
		case custom_size:
			switch (pField->u32Size) {
			case 1: fSetRet = SetDataNUMBER<std::uint8_t>(wsvData, u64Offset, false); break;
			case 2: fSetRet = SetDataNUMBER<std::uint16_t>(wsvData, u64Offset, fShouldSwap); break;
			case 4: fSetRet = SetDataNUMBER<std::uint32_t>(wsvData, u64Offset, fShouldSwap); break;
			case 8: fSetRet = SetDataNUMBER<std::uint64_t>(wsvData, u64Offset, fShouldSwap); break;
			default: break;
			}
			break;
		case type_bool:
			fSetRet = SetDataBool(wsvData, u64Offset);
			break;
		case type_int8:
			fSetRet = SetDataNUMBER<std::int8_t>(wsvData, u64Offset, false);
			break;
		case type_uint8:
			fSetRet = SetDataNUMBER<std::uint8_t>(wsvData, u64Offset, false);
			break;
		case type_int16:
			fSetRet = SetDataNUMBER<std::int16_t>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_uint16:
			fSetRet = SetDataNUMBER<std::uint16_t>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_int32:
			fSetRet = SetDataNUMBER<std::int32_t>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_uint32:
			fSetRet = SetDataNUMBER<std::uint32_t>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_int64:
			fSetRet = SetDataNUMBER<std::int64_t>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_uint64:
			fSetRet = SetDataNUMBER<std::uint64_t>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_float:
			fSetRet = SetDataNUMBER<float>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_double:
			fSetRet = SetDataNUMBER<double>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_time32:
			fSetRet = SetDataTimeT<__time32_t>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_time64:
			fSetRet = SetDataTimeT<__time64_t>(wsvData, u64Offset, fShouldSwap);
			break;
		case type_filetime:
			fSetRet = SetDataFILETIME(wsvData, u64Offset, fShouldSwap);
			break;
		case type_systemtime:
			fSetRet = SetDataSYSTEMTIME(wsvData, u64Offset, fShouldSwap);
			break;
		case type_guid:
			fSetRet = SetDataGUID(wsvData, u64Offset, fShouldSwap);
			break;
		default:
			break;
		}

		if (!fSetRet) {
			::MessageBoxW(m_Wnd, L"Incorrect input data.", L"Incorrect input data", MB_ICONERROR);
			return;
		}
	}
	else if (pLDI->iSubItem == COL_DESCR) {
		pField->wstrDescr = wsvData;
	}

	RedrawHexCtrl();
}

void CHexDlgTemplMgr::WMNotifySplitter(NMHDR* pNMHDR) {
	if (pNMHDR->code == GDIUT::CSplitter::SPLITTER_MSG_RESIZEEND) {
		m_DynLayout.Enable(true);
	}
}

void CHexDlgTemplMgr::WMNotifyTreeGetDispInfo(NMHDR* pNMHDR) {
	const auto pDispInfo = reinterpret_cast<NMTVDISPINFOW*>(pNMHDR);
	const auto pItem = &pDispInfo->item;
	if ((pItem->mask & TVIF_TEXT) == 0 || pItem->cchTextMax <= 0)
		return;

	const std::wstring* pwstr { };
	const auto uzItemData = m_WndTree.GetItemData(pItem->hItem);
	if (m_WndTree.GetParentItem(pItem->hItem) == nullptr) { //Root node.
		const auto pTemplate = reinterpret_cast<PCTEMPLATE>(uzItemData);
		if (pTemplate == nullptr) {
			return;
		}
		pwstr = &pTemplate->wstrName;
	}
	else {
		const auto pField = reinterpret_cast<PCTEMPLATEFIELD>(uzItemData);
		if (pField == nullptr) {
			return;
		}
		pwstr = &pField->wstrName;
	}

	const auto cchCopy = (std::min)(pwstr->size(), static_cast<std::size_t>(pItem->cchTextMax - 1));
	std::copy_n(pwstr->begin(), cchCopy, pItem->pszText);
	pItem->pszText[cchCopy] = L'\0';
}

void CHexDlgTemplMgr::WMNotifyTreeItemChanged(NMHDR* pNMHDR) {
	const auto pTree = reinterpret_cast<LPNMTREEVIEWW>(pNMHDR);
	const auto pItemNew = &pTree->itemNew;
	if (pItemNew->hItem == nullptr) { //Null item was selected (SelectItem(nullptr)).
		return;
	}

	const auto pItemOld = &pTree->itemOld;
	const auto hItemParent = m_WndTree.GetParentItem(pItemNew->hItem);
	const auto pTemplateField = reinterpret_cast<PCTEMPLATEFIELD>(m_WndTree.GetItemData(pItemNew->hItem));

	//Item was changed by m_WndTree.SelectItem (from list) or by m_WndTree.DeleteItem.
	//If hItemParent==nullptr and action==TVC_UNKNOWN, it was RClick on root node.
	if (pTree->action == TVC_UNKNOWN && hItemParent != nullptr && !m_fTreeClickedWithMouse) {
		SetHexSelByField(pTemplateField);
		return;
	}

	m_fTreeClickedWithMouse = false;

	const auto pTemplateCurr = GetTreeSelectedTemplate();
	if (pTemplateCurr == nullptr) {
		return;
	}

	if (hItemParent != nullptr && pTemplateField == nullptr) {
		return;
	}

	m_fListGuardEvent = true; //To not trigger OnListItemChanged on the way.
	bool fRootNodeClick { false };
	PCTEMPLATEFIELD pFieldCurr { };
	PCVecTemplateField pVecCurrFields { };
	const auto pTemplPrev = GetTemplateFromTree(pItemOld->hItem);
	const auto pTemplCurr = GetTemplateFromTree(pItemNew->hItem);
	const auto u64TemplateIDPrev = pTemplPrev != nullptr ? pTemplPrev->u64TemplateID : 0ULL;
	const auto u64TemplateIDCurr = pTemplCurr != nullptr ? pTemplCurr->u64TemplateID : 0ULL;

	m_ListEx.SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED); //Deselect all items.

	if (hItemParent == nullptr) { //Root item.
		fRootNodeClick = true;
		pVecCurrFields = &pTemplateCurr->vecFields; //On Root item click, set pVecCurrFields to Template's main vecFields.
		m_hTreeCurrParent = pItemNew->hItem;
	}
	else { //Child items.
		pFieldCurr = pTemplateField;
		if (pFieldCurr->pFieldParent == nullptr) {
			if (pFieldCurr->vecNested.empty()) { //On first level child items, set pVecCurrFields to Template's main vecFields.
				pVecCurrFields = &pTemplateCurr->vecFields;
				m_hTreeCurrParent = hItemParent;
			}
			else { //If it's nested Fields vector, set pVecCurrFields to it.
				fRootNodeClick = true;
				pVecCurrFields = &pFieldCurr->vecNested;
				m_hTreeCurrParent = pItemNew->hItem;
			}
		}
		else { //If it's nested Field, set pVecCurrFields to parent Fields' vecNested.
			if (pFieldCurr->vecNested.empty()) {
				pVecCurrFields = &pFieldCurr->pFieldParent->vecNested;
				m_hTreeCurrParent = hItemParent;
			}
			else {
				fRootNodeClick = true;
				pVecCurrFields = &pFieldCurr->vecNested;
				m_hTreeCurrParent = pItemNew->hItem;
			}
		}
	}

	//To not trigger SetItemCountEx, which is slow, every time the Tree item changes.
	//But only if Fields vector changes, or other applied template has been clicked.
	if ((pVecCurrFields != m_pVecFieldsCurr) || (u64TemplateIDPrev != u64TemplateIDCurr)) {
		m_pVecFieldsCurr = pVecCurrFields;
		m_ListEx.SetItemCountEx(static_cast<int>(m_pVecFieldsCurr->size()), LVSICF_NOSCROLL);
	}

	UpdateStaticText();

	if (!fRootNodeClick) {
		int iIndexHighlight { 0 }; //Index to highlight in the list.
		auto hChild = m_WndTree.GetNextItem(hItemParent, TVGN_CHILD);
		while (hChild != pItemNew->hItem) { //Checking for currently selected item in the tree.
			++iIndexHighlight;
			hChild = m_WndTree.GetNextSiblingItem(hChild);
		}
		m_ListEx.SetItemState(iIndexHighlight, LVIS_SELECTED, LVIS_SELECTED);
		m_ListEx.EnsureVisible(iIndexHighlight, FALSE);
	}

	SetHexSelByField(pFieldCurr);
	m_fListGuardEvent = false;
}

void CHexDlgTemplMgr::WMNotifyTreeLClick([[maybe_unused]] NMHDR* pNMHDR) {
	POINT ptScreen;
	::GetCursorPos(&ptScreen);
	m_WndTree.ScreenToClient(&ptScreen);
	UINT uFlags { };
	if (const auto hItem = m_WndTree.HitTest(ptScreen, &uFlags);
		(hItem != nullptr) && (uFlags & TVHT_ONITEM)) { //Some item was clicked.
		m_fTreeClickedWithMouse = true;

		//The code below is to trigger the TVN_SELCHANGEDW event,
		//when already selected tree item is left-mouse clicked.
		if (m_WndTree.GetSelectedItem() == hItem) { //Already selected item was left-mouse clicked.
			m_WndTree.SelectItem(nullptr);
			m_WndTree.SelectItem(hItem);
		}
	}
}

void CHexDlgTemplMgr::WMNotifyTreeRClick([[maybe_unused]] NMHDR* pNMHDR) {
	POINT ptScreen;
	::GetCursorPos(&ptScreen);
	POINT ptTree = ptScreen;
	m_WndTree.ScreenToClient(&ptTree);
	const auto hTreeItem = m_WndTree.HitTest(ptTree);
	const auto fHitTest = hTreeItem != nullptr;
	const auto fHasApplied = HasApplied();

	if (fHitTest) {
		m_fTreeClickedWithMouse = true;
		m_WndTree.SelectItem(hTreeItem);
	}

	m_MenuTree.EnableItem(static_cast<UINT>(EMenuID::IDM_TREE_RNDCOLORS), fHasApplied && fHitTest);
	m_MenuTree.EnableItem(static_cast<UINT>(EMenuID::IDM_TREE_DISAPPLY), fHasApplied && fHitTest);
	m_MenuTree.EnableItem(static_cast<UINT>(EMenuID::IDM_TREE_DISAPPLYALL), fHasApplied);
	m_MenuTree.TrackPopupMenu(ptScreen.x, ptScreen.y, m_Wnd);
}

auto CHexDlgTemplMgr::WMSize(const MSG& msg)->INT_PTR {
	const auto wWidth = LOWORD(msg.lParam);
	if (msg.wParam != SIZE_MINIMIZED && wWidth > 110) {
		m_SplitVert.SetEdges(100, wWidth - 10);
	}

	return TRUE;
}

auto CHexDlgTemplMgr::TreeSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIDSubclass,
	 [[maybe_unused]] DWORD_PTR dwRefData)->LRESULT {
	switch (uMsg) {
	case WM_KILLFOCUS:
		return 0; //Do nothing when Tree loses focus, to save current selection.
	case WM_LBUTTONDOWN:
		::SetFocus(hWnd);
		break;
	case WM_NCDESTROY:
		::RemoveWindowSubclass(hWnd, TreeSubclassProc, uIDSubclass);
		break;
	default:
		break;
	}

	return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
}