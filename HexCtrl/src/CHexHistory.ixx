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
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <ranges>
#include <span>
#include <vector>
export module HEXCTRL:CHexHistory;

namespace HEXCTRL::INTERNAL {
	class CHexCtrl; //Forward declaration—no circular dependency!

	class CHexHistory final {
	public:
		struct HOSTOPERS {
			CHexCtrl* pCtrl { };
			bool (*pfnRead)(CHexCtrl*, HEXSPAN, SpanByte) { };
			bool (*pfnWrite)(CHexCtrl*, HEXSPAN, SpanCByte) { };
			bool (*pfnInsert)(CHexCtrl*, std::uint64_t, SpanCByte) { };
			bool (*pfnDelete)(CHexCtrl*, HEXSPAN) { };
		};
		struct EXECSTATUS {
			bool fApplied { false };
			bool fWasOverwrite { false };
		};
		void BreakCoalescing()noexcept;
		[[nodiscard]] bool CanRedo()const noexcept;
		[[nodiscard]] bool CanUndo()const noexcept;
		void ClearAll();
		void ClearModified();
		[[nodiscard]] bool IsModified()const noexcept;
		[[nodiscard]] bool HitTest(std::uint64_t u64Offset)const;
		[[nodiscard]] bool HitTestRange(HEXSPAN hs)const;
		void Initialize(const HOSTOPERS& ho)noexcept;
		void OnOverflow(SpanCHexSpan spnSpans = { }, bool fIsDelete = false);
		void RecordUndoDelete(SpanCHexSpan spnSpansDescending);
		void RecordUndoInsert(std::uint64_t u64Offset, std::uint64_t u64Size, bool fCoalesce = false);
		void RecordUndoOverwrite(SpanCHexSpan spnSpans, bool fCoalesce = false);
		[[nodiscard]] auto Redo() -> EXECSTATUS;
		void RollbackLastDelete(std::size_t uzAppliedCount);
		[[nodiscard]] bool TryCoalesceInsertedLowNibble(std::uint64_t u64Offset)const noexcept;
		[[nodiscard]] auto Undo() -> EXECSTATUS;
	private:
		struct UNDO;
		void ApplyDelete(HEXSPAN hs);
		void ApplyInsert(std::uint64_t u64Offset, std::uint64_t u64Size);
		void ApplyOverwrite(HEXSPAN hs);
		void EvictOldestIfNeeded(std::uint64_t u64IncomingBytes);
		void MergeSortedSpans();
		void OnHistoryBranched();
		void Rebuild();
		[[nodiscard]] static auto CalcStepBytes(const std::vector<UNDO>& vecStep)noexcept -> std::uint64_t;
		[[nodiscard]] static constexpr auto SpanEnd(HEXSPAN hs)noexcept -> std::uint64_t;
	private:
		static constexpr auto s_u32MaxUndoBytes { 0x04000000U }; //64MB max undo/redo memory budget.
		static constexpr auto s_uzInvalidIndex { (std::numeric_limits<std::size_t>::max)() };
		static constexpr auto s_uzMaxCoalesceBytes { 4096U };

		//We store m_vecUndo as std::vector<std::vector<UNDO>> because a single user action
		//can modify multiple non-contiguous spans at once (e.g. making selection with Alt).
		std::vector<std::vector<UNDO>> m_vecUndo;
		std::vector<std::vector<UNDO>> m_vecRedo;
		VecHexSpan m_vecDirtySpans; //Sorted, non-overlapping dirty spans.
		HOSTOPERS m_HOpers;

		//m_uzCleanIndex is the exact depth of m_vecUndo at the moment the data was last saved (or loaded).
		//Think of m_vecUndo as a timeline of edit steps:
		//m_uzCleanIndex is a bookmark pointing to the "clean" position on that timeline.
		std::size_t m_uzCleanIndex { 0 };

		//Tracks whether the last saved (or initially loaded) state of the data can no longer be reached via Undo/Redo.
		//Ensuring that IsModified() permanently stays true until the next save (ClearModified()) or reload (ClearAll()).
		bool m_fSavePointLost { false };
		bool m_fHasDelete { false }; //At least one deletion is active relative to the save state (keeps IsModified() true even when m_vecDirtySpans is empty).

		//This is a state gate inside CHexHistory that tracks whether the top entry on m_vecUndo
		//was created by an uninterrupted, single-byte typing stream - meaning that the next typed 
		//byte/nibble can be merged into it instead of pushing a new undo step.
		bool m_fCanCoalesce { false };
	};
}

using namespace HEXCTRL::INTERNAL;

struct CHexHistory::UNDO {
	enum class EType : std::uint8_t { UNDO_OVERWRITE, UNDO_INSERT, UNDO_DELETE };
	EType                  eType { EType::UNDO_OVERWRITE };
	std::uint64_t          u64Offset { };
	std::uint64_t          u64Size { }; //Bytes count for UNDO_INSERT where vecData is empty, or vecData.size() otherwise.
	std::vector<std::byte> vecData;     //Original bytes (used for OVERWRITE and DELETE undo).
};


void CHexHistory::BreakCoalescing()noexcept {
	m_fCanCoalesce = false;
}

bool CHexHistory::CanRedo()const noexcept {
	return !m_vecRedo.empty();
}

bool CHexHistory::CanUndo()const noexcept {
	return !m_vecUndo.empty();
}

void CHexHistory::ClearAll() {
	m_vecUndo.clear();
	m_vecRedo.clear();
	m_vecDirtySpans.clear();
	m_uzCleanIndex = 0;
	m_fSavePointLost = false;
	m_fHasDelete = false;
	m_fCanCoalesce = false;
}

void CHexHistory::ClearModified() {
	m_vecDirtySpans.clear();
	m_uzCleanIndex = m_vecUndo.size();
	m_fSavePointLost = false;
	m_fHasDelete = false;
	m_fCanCoalesce = false;
}

bool CHexHistory::IsModified()const noexcept {
	return !m_vecDirtySpans.empty() || m_fHasDelete || m_fSavePointLost;
}

bool CHexHistory::HitTest(std::uint64_t u64Offset)const {
	if (m_vecDirtySpans.empty()) {
		return false;
	}

	const auto it = std::upper_bound(m_vecDirtySpans.begin(), m_vecDirtySpans.end(), u64Offset,
		[](std::uint64_t u64Val, const HEXSPAN& hs)noexcept { return u64Val < hs.ullOffset; });
	if (it == m_vecDirtySpans.begin()) {
		return false;
	}

	const auto& hsPrev = *(it - 1);
	return u64Offset < SpanEnd(hsPrev);
}

bool CHexHistory::HitTestRange(HEXSPAN hs)const {
	if (m_vecDirtySpans.empty() || hs.ullSize == 0) {
		return false;
	}

	const auto u64RangeEnd = SpanEnd(hs);

	auto it = std::upper_bound(m_vecDirtySpans.begin(), m_vecDirtySpans.end(), hs.ullOffset,
		[](std::uint64_t u64Val, const HEXSPAN& span)noexcept { return u64Val < span.ullOffset; });
	if (it != m_vecDirtySpans.begin()) {
		--it;
	}

	for (; it != m_vecDirtySpans.end() && it->ullOffset < u64RangeEnd; ++it) {
		if (SpanEnd(*it) > hs.ullOffset) {
			return true;
		}
	}

	return false;
}

void CHexHistory::Initialize(const HOSTOPERS& ho)noexcept {
	m_HOpers = ho;
}

void CHexHistory::OnOverflow(SpanCHexSpan spnSpans, bool fIsDelete) {
	m_vecUndo.clear();
	m_vecRedo.clear();
	m_uzCleanIndex = s_uzInvalidIndex;
	m_fSavePointLost = true;
	m_fCanCoalesce = false;

	for (const auto& hs : spnSpans) {
		if (hs.ullSize == 0) {
			continue;
		}
		if (fIsDelete) {
			ApplyDelete(hs);
			m_fHasDelete = true;
		}
		else {
			ApplyOverwrite(hs);
		}
	}

	if (!fIsDelete) {
		MergeSortedSpans();
	}
}

void CHexHistory::RecordUndoDelete(SpanCHexSpan spnSpansDescending) {
	if (spnSpansDescending.empty()) {
		return;
	}

	m_vecRedo.clear();
	m_fCanCoalesce = false;
	OnHistoryBranched();

	const auto u64TotalSize = std::accumulate(spnSpansDescending.begin(), spnSpansDescending.end(), std::uint64_t { 0 },
		[](std::uint64_t u64Sum, const HEXSPAN& hs)noexcept { return u64Sum + hs.ullSize; });

	if (u64TotalSize > s_u32MaxUndoBytes) {
		OnOverflow(spnSpansDescending, true);
		return;
	}

	EvictOldestIfNeeded(u64TotalSize);

	auto& vecUndo = m_vecUndo.emplace_back();
	try {
		vecUndo.reserve(spnSpansDescending.size());
		for (const auto& hs : spnSpansDescending) {
			if (hs.ullSize == 0) {
				continue;
			}
			auto& step = vecUndo.emplace_back(UNDO { .eType { UNDO::EType::UNDO_DELETE },
				.u64Offset { hs.ullOffset }, .u64Size { hs.ullSize } });
			step.vecData.resize(static_cast<std::size_t>(hs.ullSize));
			if (!m_HOpers.pfnRead(m_HOpers.pCtrl, hs, step.vecData)) {
				OnOverflow(spnSpansDescending, true);
				return;
			}
		}
	}
	catch (const std::bad_alloc&) {
		OnOverflow(spnSpansDescending, true);
		return;
	}

	for (const auto& hs : spnSpansDescending) {
		if (hs.ullSize > 0) {
			ApplyDelete(hs);
			m_fHasDelete = true;
		}
	}
}

void CHexHistory::RecordUndoInsert(std::uint64_t u64Offset, std::uint64_t u64Size, bool fCoalesce) {
	if (u64Size == 0) {
		return;
	}

	if (u64Size > s_u32MaxUndoBytes) {
		m_vecRedo.clear();
		m_fCanCoalesce = false;
		OnHistoryBranched();
		const HEXSPAN hs { .ullOffset { u64Offset }, .ullSize { u64Size } };
		OnOverflow({ &hs, 1 }, false);
		return;
	}

	m_vecRedo.clear();
	OnHistoryBranched();

	if (fCoalesce && m_fCanCoalesce && u64Size == 1 && !m_vecUndo.empty() && m_vecUndo.back().size() == 1
		&& m_uzCleanIndex != m_vecUndo.size()) {
		auto& last = m_vecUndo.back().front();
		if (last.eType == UNDO::EType::UNDO_INSERT && last.u64Size < s_uzMaxCoalesceBytes
			&& u64Offset == last.u64Offset + last.u64Size) {
			last.u64Size += u64Size;
			ApplyInsert(u64Offset, u64Size);
			MergeSortedSpans();
			return;
		}
	}

	m_fCanCoalesce = fCoalesce && (u64Size == 1);
	EvictOldestIfNeeded(0);
	auto& vecUndo = m_vecUndo.emplace_back();
	vecUndo.emplace_back(UNDO { .eType { UNDO::EType::UNDO_INSERT }, .u64Offset { u64Offset }, .u64Size { u64Size } });
	ApplyInsert(u64Offset, u64Size);
	MergeSortedSpans();
}

void CHexHistory::RecordUndoOverwrite(SpanCHexSpan spnSpans, bool fCoalesce) {
	if (spnSpans.empty()) {
		return;
	}

	const bool fSingleByte = (spnSpans.size() == 1 && spnSpans[0].ullSize == 1);

	//Coalesce consecutive 1-byte typing overwrites into the top undo entry
	//unless the current undo depth is a saved clean point.
	if (fCoalesce && m_fCanCoalesce && fSingleByte
		&& !m_vecUndo.empty() && m_vecUndo.back().size() == 1 && m_uzCleanIndex != m_vecUndo.size()) {
		auto& last = m_vecUndo.back().front();
		const auto u64Off = spnSpans[0].ullOffset;
		if (last.eType == UNDO::EType::UNDO_OVERWRITE && last.vecData.size() < s_uzMaxCoalesceBytes) {
			if (u64Off == last.u64Offset + last.vecData.size() - 1) {
				m_vecRedo.clear();
				ApplyOverwrite(spnSpans[0]);
				MergeSortedSpans();
				return;
			}
			if (u64Off == last.u64Offset + last.vecData.size()) {
				std::byte bOrig { };
				if (m_HOpers.pfnRead(m_HOpers.pCtrl, spnSpans[0], { &bOrig, 1 })) {
					m_vecRedo.clear();
					last.vecData.emplace_back(bOrig);
					ApplyOverwrite(spnSpans[0]);
					MergeSortedSpans();
					return;
				}
			}
		}
	}

	m_vecRedo.clear();
	m_fCanCoalesce = fCoalesce && fSingleByte;
	OnHistoryBranched();
	const auto u64TotalSize = std::accumulate(spnSpans.begin(), spnSpans.end(), std::uint64_t { 0 },
		[](std::uint64_t u64Sum, const HEXSPAN& hs)noexcept { return u64Sum + hs.ullSize; });

	if (u64TotalSize > s_u32MaxUndoBytes) {
		OnOverflow(spnSpans, false);
		return;
	}

	EvictOldestIfNeeded(u64TotalSize);

	auto& vecUndo = m_vecUndo.emplace_back();
	try {
		vecUndo.reserve(spnSpans.size());
		for (const auto& hs : spnSpans) {
			auto& step = vecUndo.emplace_back(UNDO { .u64Offset { hs.ullOffset } });
			step.vecData.resize(static_cast<std::size_t>(hs.ullSize));
			if (!m_HOpers.pfnRead(m_HOpers.pCtrl, hs, step.vecData)) {
				OnOverflow(spnSpans, false);
				return;
			}
		}
	}
	catch (const std::bad_alloc&) {
		OnOverflow(spnSpans, false);
		return;
	}

	for (const auto& hs : spnSpans) {
		if (hs.ullSize > 0) {
			ApplyOverwrite(hs);
		}
	}

	MergeSortedSpans();
}

auto CHexHistory::Redo()->EXECSTATUS {
	m_fCanCoalesce = false;
	if (m_vecRedo.empty()) {
		return { };
	}

	const auto& vecRedo = m_vecRedo.back();
	const bool fWasOverwrite = (!vecRedo.empty() && vecRedo.front().eType == UNDO::EType::UNDO_OVERWRITE);
	//Multi-span UNDO_INSERT entries in m_vecRedo are stored in ascending offset order
	//(produced when Undo() reversed a descending UNDO_DELETE). Iterate in reverse so
	//higher offsets are deleted before lower offsets shift them.
	const bool fReverse = (!vecRedo.empty() && vecRedo.front().eType == UNDO::EType::UNDO_INSERT);

	try {
		std::vector<UNDO> vecUndoNew;
		vecUndoNew.reserve(vecRedo.size());
		m_vecUndo.reserve(m_vecUndo.size() + 1); //Pre-reserve so emplace_back in Phase 2 is noexcept.

		//Phase 1: Prepare and read all inverse snapshots before mutating any data.
		const auto lmbPrepare = [&](const UNDO& redo)->bool {
			switch (redo.eType) {
			case UNDO::EType::UNDO_OVERWRITE: {
				auto& undo = vecUndoNew.emplace_back(UNDO { .eType { UNDO::EType::UNDO_OVERWRITE },
					.u64Offset { redo.u64Offset }, .u64Size { redo.vecData.size() } });
				undo.vecData.resize(redo.vecData.size());
				return m_HOpers.pfnRead(m_HOpers.pCtrl, { redo.u64Offset, redo.vecData.size() }, undo.vecData);
			}
			case UNDO::EType::UNDO_DELETE: {
				vecUndoNew.emplace_back(UNDO { .eType { UNDO::EType::UNDO_INSERT },
					.u64Offset { redo.u64Offset }, .u64Size { redo.vecData.size() } });
				return true;
			}
			case UNDO::EType::UNDO_INSERT: {
				auto& undo = vecUndoNew.emplace_back(UNDO { .eType { UNDO::EType::UNDO_DELETE },
					.u64Offset { redo.u64Offset }, .u64Size { redo.u64Size } });
				undo.vecData.resize(static_cast<std::size_t>(redo.u64Size));
				return m_HOpers.pfnRead(m_HOpers.pCtrl, { redo.u64Offset, redo.u64Size }, undo.vecData);
			}
			}
			return false;
			};

		if (fReverse) {
			for (const auto& redo : std::views::reverse(vecRedo)) {
				if (!lmbPrepare(redo)) {
					return { };
				}
			}
		}
		else {
			for (const auto& redo : vecRedo) {
				if (!lmbPrepare(redo)) {
					return { };
				}
			}
		}

		//Phase 2: Commit mutations (no allocations happen here).
		const auto lmbApply = [&](const UNDO& redo)->bool {
			switch (redo.eType) {
			case UNDO::EType::UNDO_OVERWRITE:
				return m_HOpers.pfnWrite(m_HOpers.pCtrl, { redo.u64Offset, redo.vecData.size() }, redo.vecData);
			case UNDO::EType::UNDO_DELETE:
				return m_HOpers.pfnInsert(m_HOpers.pCtrl, redo.u64Offset, redo.vecData);
			case UNDO::EType::UNDO_INSERT:
				return m_HOpers.pfnDelete(m_HOpers.pCtrl, { redo.u64Offset, redo.u64Size });
			}
			return false;
			};

		if (fReverse) {
			for (const auto& redo : std::views::reverse(vecRedo)) {
				if (!lmbApply(redo)) {
					return { };
				}
			}
		}
		else {
			for (const auto& redo : vecRedo) {
				if (!lmbApply(redo)) {
					return { };
				}
			}
		}

		m_vecUndo.emplace_back(std::move(vecUndoNew));
		m_vecRedo.pop_back();
	}
	catch (const std::bad_alloc&) {
		return { };
	}

	Rebuild();

	return { .fApplied { true }, .fWasOverwrite { fWasOverwrite } };
}

void CHexHistory::RollbackLastDelete(std::size_t uzAppliedCount) {
	if (!m_vecUndo.empty()) {
		if (uzAppliedCount == 0) {
			m_vecUndo.pop_back();
		}
		else if (uzAppliedCount < m_vecUndo.back().size()) {
			m_vecUndo.back().resize(uzAppliedCount);
		}
	}

	m_fCanCoalesce = false;
	Rebuild();
}

bool CHexHistory::TryCoalesceInsertedLowNibble(std::uint64_t u64Offset)const noexcept {
	if (!m_fCanCoalesce || m_vecUndo.empty() || m_vecUndo.back().size() != 1
		|| m_uzCleanIndex == m_vecUndo.size()) {
		return false;
	}

	const auto& last = m_vecUndo.back().front();
	return last.eType == UNDO::EType::UNDO_INSERT && u64Offset == (last.u64Offset + last.u64Size - 1);
}

auto CHexHistory::Undo()->EXECSTATUS {
	m_fCanCoalesce = false;
	if (m_vecUndo.empty()) {
		return { };
	}

	const auto& vecUndoLast = m_vecUndo.back();
	const bool fWasOverwrite = (!vecUndoLast.empty() && vecUndoLast.front().eType == UNDO::EType::UNDO_OVERWRITE);
	//This flag ensures that multi-span deletions are re-inserted from lowest offset
	//to highest offset, so earlier insertions don't shift the offsets of later ones.
	const bool fReverse = (!vecUndoLast.empty() && vecUndoLast.front().eType == UNDO::EType::UNDO_DELETE);

	try {
		std::vector<UNDO> vecRedoNew;
		vecRedoNew.reserve(vecUndoLast.size());
		m_vecRedo.reserve(m_vecRedo.size() + 1); //Pre-reserve so emplace_back in Phase 2 is noexcept.

		//Phase 1: Prepare and read all inverse snapshots before mutating any data.
		const auto lmbPrepare = [&](const UNDO& undo)->bool {
			switch (undo.eType) {
			case UNDO::EType::UNDO_OVERWRITE: {
				auto& redo = vecRedoNew.emplace_back(UNDO { .eType { UNDO::EType::UNDO_OVERWRITE },
					.u64Offset { undo.u64Offset }, .u64Size { undo.vecData.size() } });
				redo.vecData.resize(undo.vecData.size());
				return m_HOpers.pfnRead(m_HOpers.pCtrl, { undo.u64Offset, undo.vecData.size() }, redo.vecData);
			}
			case UNDO::EType::UNDO_INSERT: {
				auto& redo = vecRedoNew.emplace_back(UNDO { .eType { UNDO::EType::UNDO_DELETE },
					.u64Offset { undo.u64Offset }, .u64Size { undo.u64Size } });
				redo.vecData.resize(static_cast<std::size_t>(undo.u64Size));
				return m_HOpers.pfnRead(m_HOpers.pCtrl, { undo.u64Offset, undo.u64Size }, redo.vecData);
			}
			case UNDO::EType::UNDO_DELETE: {
				vecRedoNew.emplace_back(UNDO { .eType { UNDO::EType::UNDO_INSERT },
					.u64Offset { undo.u64Offset }, .u64Size { undo.vecData.size() } });
				return true;
			}
			}
			return false;
			};

		if (fReverse) {
			for (const auto& undo : std::views::reverse(vecUndoLast)) {
				if (!lmbPrepare(undo)) {
					return { };
				}
			}
		}
		else {
			for (const auto& undo : vecUndoLast) {
				if (!lmbPrepare(undo)) {
					return { };
				}
			}
		}

		//Phase 2: Commit mutations (no allocations happen here).
		const auto lmbApply = [&](const UNDO& undo)->bool {
			switch (undo.eType) {
			case UNDO::EType::UNDO_OVERWRITE:
				return m_HOpers.pfnWrite(m_HOpers.pCtrl, { undo.u64Offset, undo.vecData.size() }, undo.vecData);
			case UNDO::EType::UNDO_INSERT:
				return m_HOpers.pfnDelete(m_HOpers.pCtrl, { undo.u64Offset, undo.u64Size });
			case UNDO::EType::UNDO_DELETE:
				return m_HOpers.pfnInsert(m_HOpers.pCtrl, undo.u64Offset, undo.vecData);
			}
			return false;
			};

		if (fReverse) {
			for (const auto& undo : std::views::reverse(vecUndoLast)) {
				if (!lmbApply(undo)) {
					return { };
				}
			}
		}
		else {
			for (const auto& undo : vecUndoLast) {
				if (!lmbApply(undo)) {
					return { };
				}
			}
		}

		m_vecUndo.pop_back();
		m_vecRedo.emplace_back(std::move(vecRedoNew));
	}
	catch (const std::bad_alloc&) {
		return { };
	}

	Rebuild();

	return { .fApplied { true }, .fWasOverwrite { fWasOverwrite } };
}


//Private members.

void CHexHistory::ApplyDelete(HEXSPAN hs) {
	const auto u64DelBeg = hs.ullOffset;
	const auto u64DelEnd = SpanEnd(hs);

	//Update tracked dirty spans after removing [u64DelBeg, u64DelEnd):
	// - Spans entirely before the deletion stay untouched.
	// - Spans entirely after the deletion shift left by hs.ullSize.
	// - Spans overlapping the deletion are trimmed (or joined if the deletion punched a hole inside one).
	VecHexSpan vecUpdated;
	vecUpdated.reserve(m_vecDirtySpans.size());
	for (const auto& span : m_vecDirtySpans) {
		const auto u64SpanBeg = span.ullOffset;
		const auto u64SpanEnd = SpanEnd(span);

		if (u64SpanEnd <= u64DelBeg) {
			vecUpdated.emplace_back(span);
		}
		else if (u64SpanBeg >= u64DelEnd) {
			vecUpdated.emplace_back(HEXSPAN { .ullOffset { u64SpanBeg - hs.ullSize }, .ullSize { span.ullSize } });
		}
		else {
			const auto u64Prefix = (u64SpanBeg < u64DelBeg) ? (u64DelBeg - u64SpanBeg) : 0ULL;
			const auto u64Suffix = (u64SpanEnd > u64DelEnd) ? (u64SpanEnd - u64DelEnd) : 0ULL;
			if (u64Prefix + u64Suffix > 0) {
				vecUpdated.emplace_back(HEXSPAN { .ullOffset { (std::min)(u64SpanBeg, u64DelBeg) },
					.ullSize { u64Prefix + u64Suffix } });
			}
		}
	}
	m_vecDirtySpans = std::move(vecUpdated);
}

void CHexHistory::ApplyInsert(std::uint64_t u64Offset, std::uint64_t u64Size) {
	for (auto& span : m_vecDirtySpans) {
		if (span.ullOffset >= u64Offset) {
			span.ullOffset += u64Size;
		}
		else if (SpanEnd(span) > u64Offset) {
			span.ullSize += u64Size;
		}
	}
	m_vecDirtySpans.emplace_back(u64Offset, u64Size);
}

void CHexHistory::ApplyOverwrite(HEXSPAN hs) {
	m_vecDirtySpans.emplace_back(hs);
}

void CHexHistory::EvictOldestIfNeeded(std::uint64_t u64IncomingBytes) {
	if (m_vecUndo.empty()) {
		return;
	}

	constexpr std::size_t uzMaxUndoSteps { 4096U };
	auto u64TotalBytes = u64IncomingBytes;
	for (const auto& step : m_vecUndo) {
		u64TotalBytes += CalcStepBytes(step);
	}
	for (const auto& step : m_vecRedo) {
		u64TotalBytes += CalcStepBytes(step);
	}

	std::size_t uzEvictCount { 0 };
	while (uzEvictCount < m_vecUndo.size()
		&& (u64TotalBytes > s_u32MaxUndoBytes || (m_vecUndo.size() - uzEvictCount) >= uzMaxUndoSteps)) {
		u64TotalBytes -= CalcStepBytes(m_vecUndo[uzEvictCount]);
		++uzEvictCount;
	}

	if (uzEvictCount == 0) {
		return;
	}

	m_vecUndo.erase(m_vecUndo.begin(), m_vecUndo.begin() + static_cast<std::ptrdiff_t>(uzEvictCount));
	if (m_uzCleanIndex != s_uzInvalidIndex) {
		if (m_uzCleanIndex >= uzEvictCount) {
			m_uzCleanIndex -= uzEvictCount;
		}
		else {
			m_uzCleanIndex = s_uzInvalidIndex;
			m_fSavePointLost = true;
		}
	}
}

void CHexHistory::OnHistoryBranched() {
	if (m_uzCleanIndex != s_uzInvalidIndex && m_vecUndo.size() < m_uzCleanIndex) {
		m_uzCleanIndex = s_uzInvalidIndex;
		m_fSavePointLost = true;
	}
}

void CHexHistory::MergeSortedSpans() {
	if (m_vecDirtySpans.size() <= 1) {
		return;
	}

	std::ranges::sort(m_vecDirtySpans, { }, &HEXSPAN::ullOffset);

	VecHexSpan vecMerged;
	vecMerged.reserve(m_vecDirtySpans.size());
	vecMerged.emplace_back(m_vecDirtySpans.front());

	for (std::size_t i = 1; i < m_vecDirtySpans.size(); ++i) {
		auto& back = vecMerged.back();
		const auto& curr = m_vecDirtySpans[i];
		const auto u64BackEnd = SpanEnd(back);
		if (curr.ullOffset <= u64BackEnd) {
			const auto u64End = (std::max)(u64BackEnd, SpanEnd(curr));
			back.ullSize = u64End - back.ullOffset;
		}
		else {
			vecMerged.emplace_back(curr);
		}
	}

	m_vecDirtySpans = std::move(vecMerged);
}

void CHexHistory::Rebuild() {
	//Reconstructs m_vecDirtySpans and m_fHasDelete from scratch relative to the last saved state (m_uzCleanIndex).
	//Called after Undo(), Redo(), or RollbackLastDelete() because incremental span updates cannot be inverted directly.

	m_vecDirtySpans.clear();
	m_fHasDelete = false;

	const auto lmbReplayStep = [&](const std::vector<UNDO>& vecStep, bool fIsRedo) {
		std::vector<HEXSPAN> vecDeletes;
		std::vector<HEXSPAN> vecInserts;
		for (const auto& op : vecStep) {
			switch (op.eType) {
			case UNDO::EType::UNDO_OVERWRITE:
				ApplyOverwrite({ op.u64Offset, op.vecData.size() });
				break;
			case UNDO::EType::UNDO_INSERT:
				if (fIsRedo) {
					vecInserts.emplace_back(op.u64Offset, op.u64Size);
				}
				else {
					ApplyInsert(op.u64Offset, op.u64Size);
				}
				break;
			case UNDO::EType::UNDO_DELETE:
				vecDeletes.emplace_back(op.u64Offset, op.u64Size);
				break;
			}
		}

		//Sort multi-span inserts/deletes descending so earlier offset shifts do not invalidate subsequent spans.
		if (!vecInserts.empty()) {
			std::ranges::sort(vecInserts, std::greater<> { }, &HEXSPAN::ullOffset);
			for (const auto& hs : vecInserts) {
				ApplyInsert(hs.ullOffset, hs.ullSize);
			}
		}

		if (!vecDeletes.empty()) {
			std::ranges::sort(vecDeletes, std::greater<> { }, &HEXSPAN::ullOffset);
			for (const auto& hs : vecDeletes) {
				ApplyDelete(hs);
			}
			m_fHasDelete = true;
		}
		};

	const auto uzUndoSize = m_vecUndo.size();

	//Case 1: Save point was lost (evicted, overflowed, or branched past); all retained undo steps are dirty.
	if (m_uzCleanIndex == s_uzInvalidIndex) {
		for (const auto& vecStep : m_vecUndo) {
			lmbReplayStep(vecStep, false);
		}

		MergeSortedSpans();
		return;
	}

	//Case 2: Current timeline depth matches the save point; document is clean.
	if (uzUndoSize == m_uzCleanIndex) {
		return;
	}

	//Case 3: Current state is ahead of the save point; replay forward edits from m_uzCleanIndex to uzUndoSize.
	if (uzUndoSize > m_uzCleanIndex) {
		for (std::size_t i = m_uzCleanIndex; i < uzUndoSize; ++i) {
			lmbReplayStep(m_vecUndo[i], false);
		}

		MergeSortedSpans();
		return;
	}

	//Case 4: User undid past the save point (uzUndoSize < m_uzCleanIndex).
	//m_vecRedo is a LIFO stack where m_vecRedo[uzStartIdx] holds the inverse of step (m_uzCleanIndex - 1)
	//and m_vecRedo.back() holds the inverse of step (uzUndoSize).
	//Iterating forward from uzStartIdx to m_vecRedo.size() - 1 applies those inverse operations
	//in exact reverse-chronological order from the save point down to the current buffer state.
	const auto uzStepsPastSave = m_uzCleanIndex - uzUndoSize;
	if (m_vecRedo.size() < uzStepsPastSave) {
		m_uzCleanIndex = s_uzInvalidIndex;
		m_fSavePointLost = true;
		return;
	}

	const auto uzStartIdx = m_vecRedo.size() - uzStepsPastSave;
	for (std::size_t i = uzStartIdx; i < m_vecRedo.size(); ++i) {
		lmbReplayStep(m_vecRedo[i], true);
	}

	MergeSortedSpans();
}

auto CHexHistory::CalcStepBytes(const std::vector<UNDO>& vecStep)noexcept->std::uint64_t {
	return std::accumulate(vecStep.begin(), vecStep.end(), std::uint64_t { 0 },
		[](std::uint64_t u64Sum, const UNDO& u)noexcept { return u64Sum + u.vecData.size(); });
}

constexpr auto CHexHistory::SpanEnd(HEXSPAN hs)noexcept->std::uint64_t {
	constexpr auto u64Max = (std::numeric_limits<std::uint64_t>::max)();
	return (hs.ullSize > u64Max - hs.ullOffset) ? u64Max : (hs.ullOffset + hs.ullSize);
}