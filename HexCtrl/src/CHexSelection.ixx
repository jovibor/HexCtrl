/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include "../HexCtrl.h"
#include <algorithm>
#include <limits>
#include <numeric>
#include <ranges>
#include <vector>
export module HEXCTRL:CHexSelection;

namespace HEXCTRL::INTERNAL {
	class CHexSelection final {
	public:
		void ClearAll();
		[[nodiscard]] auto GetFirstOffset()const -> std::uint64_t;
		[[nodiscard]] auto GetLastOffset()const -> std::uint64_t;
		[[nodiscard]] auto GetLineLength()const -> std::uint32_t; //Length of the selected line. Used in block selection (with Alt).
		[[nodiscard]] auto GetOffsetByIndex(std::uint64_t u64Index)const -> std::uint64_t; //Retrieves selection's offset by index [0...GetTotalSize())
		[[nodiscard]] auto GetSelection()const -> SpanCHexSpan;
		[[nodiscard]] auto GetTotalSize()const -> std::uint64_t;
		[[nodiscard]] bool HasSelection()const;
		[[nodiscard]] bool HasSelHighlight()const;
		[[nodiscard]] bool HasContiguousSel()const; //Has contiguous selection, not multiline with Alt.
		[[nodiscard]] bool HitTest(std::uint64_t u64Offset)const;          //Is given offset within selection.
		[[nodiscard]] bool HitTestHighlight(std::uint64_t u64Offset)const; //Is given offset within highlighted selection.
		[[nodiscard]] bool HitTestRange(const HEXSPAN& hs)const; //Is there any selection within given range.
		void SetMarkStartEnd(std::uint64_t u64Offset);
		void SetSelection(SpanCHexSpan spnSel, bool fHighlight); //Set a selection or selection highlight.
	private:
		[[nodiscard]] static bool HitTestSpan(SpanCHexSpan spn, std::uint64_t u64Offset);
	private:
		VecHexSpan    m_vecSelection;    //Selection data.
		VecHexSpan    m_vecSelHighlight; //Selection highlight data.
		std::uint64_t m_u64MarkStartEnd { (std::numeric_limits<std::uint64_t>::max)() };
	};
}

using namespace HEXCTRL::INTERNAL;

void CHexSelection::ClearAll() {
	m_vecSelection.clear();
	m_vecSelHighlight.clear();
	m_u64MarkStartEnd = (std::numeric_limits<std::uint64_t>::max)();
}

auto CHexSelection::GetFirstOffset()const->std::uint64_t {
	if (!HasSelection()) {
		return { };
	}

	return m_vecSelection.front().ullOffset;
}

auto CHexSelection::GetLastOffset()const -> std::uint64_t {
	if (!HasSelection()) {
		return { };
	}

	return (std::ranges::max)(m_vecSelection | std::views::transform([](const HEXSPAN& hs) {
		return hs.ullOffset + hs.ullSize - 1; }));
}

auto CHexSelection::GetLineLength()const->std::uint32_t {
	if (!HasSelection()) {
		return { };
	}

	return static_cast<std::uint32_t>(m_vecSelection.front().ullSize);
}

auto CHexSelection::GetOffsetByIndex(std::uint64_t u64Index)const -> std::uint64_t {
	for (std::uint64_t u64Total { 0 }; const auto& hs : m_vecSelection) {
		if (u64Index < u64Total + hs.ullSize) {
			return hs.ullOffset + (u64Index - u64Total);
		}
		u64Total += hs.ullSize;
	}

	return { };
}

auto CHexSelection::GetSelection()const->SpanCHexSpan {
	return m_vecSelection;
}

auto CHexSelection::GetTotalSize()const->std::uint64_t {
	return std::accumulate(m_vecSelection.begin(), m_vecSelection.end(), std::uint64_t { 0 },
		[](std::uint64_t u64Summ, const HEXSPAN& hs) {	return u64Summ + hs.ullSize; });
}

bool CHexSelection::HasSelection()const {
	return !m_vecSelection.empty();
}

bool CHexSelection::HasSelHighlight()const {
	return !m_vecSelHighlight.empty();
}

bool CHexSelection::HasContiguousSel()const {
	return m_vecSelection.size() == 1;
}

bool CHexSelection::HitTest(std::uint64_t u64Offset)const {
	return HitTestSpan(m_vecSelection, u64Offset);
}

bool CHexSelection::HitTestHighlight(std::uint64_t u64Offset)const {
	return HitTestSpan(m_vecSelHighlight, u64Offset);
}

bool CHexSelection::HitTestRange(const HEXSPAN& hs)const {
	const auto u64RangeEnd = hs.ullOffset + hs.ullSize;
	for (const auto& item : m_vecSelection) {
		if (item.ullOffset >= u64RangeEnd) {
			break; //Vectors are sorted by ullOffset, so no subsequent span can overlap hs.
		}
		if (hs.ullOffset < (item.ullOffset + item.ullSize)) {
			return true;
		}
	}

	return false;
}

void CHexSelection::SetMarkStartEnd(std::uint64_t u64Offset) {
	if (m_u64MarkStartEnd == (std::numeric_limits<std::uint64_t>::max)()) {
		m_u64MarkStartEnd = u64Offset; //Setting selection first mark.
		return;
	}

	const auto u64Start = (std::min)(m_u64MarkStartEnd, u64Offset);
	const auto u64Size = (std::max)(m_u64MarkStartEnd, u64Offset) - u64Start + 1;
	const HEXSPAN hs { .ullOffset { u64Start }, .ullSize { u64Size } };
	SetSelection({ &hs, 1 }, false);
	m_u64MarkStartEnd = (std::numeric_limits<std::uint64_t>::max)(); //Reset back to default.
}

void CHexSelection::SetSelection(SpanCHexSpan spnSel, bool fHighlight) {
	if (!fHighlight) {
		m_vecSelHighlight.clear(); //On new selection clear all highlights.
	}

	auto& vecTarget = fHighlight ? m_vecSelHighlight : m_vecSelection;
	vecTarget.assign(spnSel.begin(), spnSel.end());
	std::ranges::sort(vecTarget, { }, &HEXSPAN::ullOffset); //Selection vectors are always sorted in ascending order.
}

bool CHexSelection::HitTestSpan(SpanCHexSpan spn, std::uint64_t u64Offset) {
	for (const auto& hs : spn) {
		if (hs.ullOffset > u64Offset) {
			break; //Vectors are sorted by ullOffset, so no subsequent span can contain u64Offset.
		}
		if (u64Offset < (hs.ullOffset + hs.ullSize)) {
			return true;
		}
	}

	return false;
}