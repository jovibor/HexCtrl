#include "CHexCtrlInit.h"
#include "CppUnitTest.h"
#include <Windows.h>
#pragma comment(lib, "user32.lib")

namespace TestHexCtrl {
	TEST_CLASS(CHistory) {
public:
	TEST_METHOD(OverwriteInsertDeleteUndoRedo) {
		const auto pHex = GetHexCtrl();
		CVirtDataResizable virt(std::vector<std::byte>(32, std::byte { 0xAA }));
		pHex->SetData({ .spnData { reinterpret_cast<std::byte*>(nullptr), virt.GetBuffer().size() },
			.pHexVirtData { &virt }, .fMutable { true }, .fResizable { true } });

		Assert::IsFalse(pHex->IsModified());
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_UNDO));
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_REDO));

		//1. Overwrite [2..4) with { 0x11, 0x22 }.
		const std::byte arrOw[] { std::byte { 0x11 }, std::byte { 0x22 } };
		pHex->ModifyData({ .eModifyMode { MODIFY_ONCE }, .spnOperData { arrOw }, .vecSpan { { 2, 2 } } });
		Assert::IsTrue(pHex->IsModified());
		Assert::IsTrue(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_UNDO));

		//2. Insert 3 bytes at offset 1 -> size becomes 35.
		const std::byte arrIns[] { std::byte { 0x99 }, std::byte { 0x98 }, std::byte { 0x97 } };
		Assert::IsTrue(pHex->InsertData(1, arrIns));
		Assert::AreEqual(35ULL, pHex->GetDataSize());

		//3. Delete [0..2) -> size becomes 33.
		Assert::IsTrue(pHex->DeleteData({ 0, 2 }));
		Assert::AreEqual(33ULL, pHex->GetDataSize());

		//Undo Delete -> back to 35
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::AreEqual(35ULL, pHex->GetDataSize());
		Assert::AreEqual(std::uint8_t { 0x99 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[1]));
		Assert::AreEqual(std::uint8_t { 0x11 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[5]));

		//Undo Insert -> back to 32.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::AreEqual(32ULL, pHex->GetDataSize());
		Assert::AreEqual(std::uint8_t { 0x11 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[2]));

		//Undo Overwrite -> back to clean initial state.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::IsFalse(pHex->IsModified());
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_UNDO));
		Assert::IsTrue(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_REDO));
		Assert::AreEqual(std::uint8_t { 0xAA }, std::to_integer<std::uint8_t>(virt.GetBuffer()[2]));

		//Redo all 3 steps.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_REDO);
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_REDO);
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_REDO);
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_REDO));
		Assert::AreEqual(33ULL, pHex->GetDataSize());
		Assert::AreEqual(std::uint8_t { 0x11 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[3]));
	}

	TEST_METHOD(SavePointsAndBranching) {
		const auto pHex = GetHexCtrl();
		CVirtDataResizable virt(std::vector<std::byte>(20, std::byte { 0x00 }));
		pHex->SetData({ .spnData { reinterpret_cast<std::byte*>(nullptr), virt.GetBuffer().size() },
			.pHexVirtData { &virt }, .fMutable { true }, .fResizable { true } });

		const std::byte arrIns[] { std::byte { 1 }, std::byte { 2 }, std::byte { 3 }, std::byte { 4 } };
		const std::byte bVal { 0xFF };
		Assert::IsTrue(pHex->InsertData(0, arrIns)); //Step 0 (size 24).
		pHex->ModifyData({ .eModifyMode { MODIFY_ONCE }, .spnOperData { &bVal, 1 }, .vecSpan { { 10, 1 } } }); //Step 1.

		//Save at depth 2 -> clean.
		pHex->ClearModified();
		Assert::IsFalse(pHex->IsModified());

		//Step 2 (ahead of save) -> dirty.
		pHex->ModifyData({ .eModifyMode { MODIFY_ONCE }, .spnOperData { &bVal, 1 }, .vecSpan { { 15, 1 } } });
		Assert::IsTrue(pHex->IsModified());

		//Undo Step 2 -> back at save point -> clean.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::IsFalse(pHex->IsModified());

		//Undo Step 1 & Step 0 (undo past save) -> dirty, size back to 20
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::IsTrue(pHex->IsModified());
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::AreEqual(20ULL, pHex->GetDataSize());
		Assert::IsTrue(pHex->IsModified());

		//Redo Step 0 & Step 1 -> back at save point -> clean.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_REDO);
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_REDO);
		Assert::IsFalse(pHex->IsModified());

		//Branch past save: undo Step 1, then make a new edit.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		pHex->ModifyData({ .eModifyMode { MODIFY_ONCE }, .spnOperData { &bVal, 1 }, .vecSpan { { 12, 1 } } });
		Assert::IsTrue(pHex->IsModified());

		//Undo everything back to depth 0 -> save point was lost, so IsModified() remains true.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_UNDO));
		Assert::IsTrue(pHex->IsModified());

		//Saving again resets clean state
		pHex->ClearModified();
		Assert::IsFalse(pHex->IsModified());
	}

	TEST_METHOD(TypingCoalescing) {
		const auto pHex = GetHexCtrl();
		const auto hWnd = pHex->GetHWND();
		CVirtDataResizable virt(std::vector<std::byte>(32, std::byte { 0x10 }));
		pHex->SetData({ .spnData { reinterpret_cast<std::byte*>(nullptr), virt.GetBuffer().size() },
			.pHexVirtData { &virt }, .fMutable { true }, .fResizable { true } });
		pHex->SetInsertMode(false); //OVR mode.
		pHex->SetCaretPos(4, true);

		//Type two hex bytes ("AB" at offset 4, "CD" at offset 5) -> 4 keystrokes coalesce into 1 undo step.
		::SendMessageW(hWnd, WM_KEYDOWN, 'A', 0);
		::SendMessageW(hWnd, WM_KEYDOWN, 'B', 0);
		::SendMessageW(hWnd, WM_KEYDOWN, 'C', 0);
		::SendMessageW(hWnd, WM_KEYDOWN, 'D', 0);
		Assert::AreEqual(std::uint8_t { 0xAB }, std::to_integer<std::uint8_t>(virt.GetBuffer()[4]));
		Assert::AreEqual(std::uint8_t { 0xCD }, std::to_integer<std::uint8_t>(virt.GetBuffer()[5]));

		//Save point splits coalescing: typing "EF" at offset 6 creates a separate undo step.
		pHex->ClearModified();
		Assert::IsFalse(pHex->IsModified());
		::SendMessageW(hWnd, WM_KEYDOWN, 'E', 0);
		::SendMessageW(hWnd, WM_KEYDOWN, 'F', 0);
		Assert::AreEqual(std::uint8_t { 0xEF }, std::to_integer<std::uint8_t>(virt.GetBuffer()[6]));
		Assert::IsTrue(pHex->IsModified());

		//Single Undo reverts only "EF" and returns cleanly to the save point.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::IsFalse(pHex->IsModified());
		Assert::AreEqual(std::uint8_t { 0xCD }, std::to_integer<std::uint8_t>(virt.GetBuffer()[5]));
		Assert::AreEqual(std::uint8_t { 0x10 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[6]));

		//Second Undo reverts "AB" and "CD" together
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_UNDO));
		Assert::AreEqual(std::uint8_t { 0x10 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[4]));
		Assert::AreEqual(std::uint8_t { 0x10 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[5]));

		//INS mode typing coalescing: insert "12" and "34" at offset 0 -> 1 undo step.
		pHex->SetInsertMode(true);
		pHex->SetCaretPos(0, true);
		::SendMessageW(hWnd, WM_KEYDOWN, '1', 0);
		::SendMessageW(hWnd, WM_KEYDOWN, '2', 0);
		::SendMessageW(hWnd, WM_KEYDOWN, '3', 0);
		::SendMessageW(hWnd, WM_KEYDOWN, '4', 0);
		Assert::AreEqual(34ULL, pHex->GetDataSize());
		Assert::AreEqual(std::uint8_t { 0x12 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[0]));
		Assert::AreEqual(std::uint8_t { 0x34 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[1]));

		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::AreEqual(32ULL, pHex->GetDataSize());
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_UNDO));
	}

	TEST_METHOD(MultiSpanDeleteUndoRedo) {
		const auto pHex = GetHexCtrl();
		std::vector<std::byte> vecInit(10);
		for (std::uint8_t i = 0; i < 10; ++i) {
			vecInit[i] = std::byte { i };
		}

		CVirtDataResizable virt(std::move(vecInit));
		pHex->SetData({ .spnData { reinterpret_cast<std::byte*>(nullptr), virt.GetBuffer().size() },
			.pHexVirtData { &virt }, .fMutable { true }, .fResizable { true } });
		pHex->SetInsertMode(true);

		//Select two non-contiguous spans [2..4) and [6..8) and delete via CMD_CARET_DELETE.
		const HEXSPAN arrSel[] { { 2, 2 }, { 6, 2 } };
		pHex->SetSelection(arrSel);
		pHex->ExecuteCmd(EHexCmd::CMD_CARET_DELETE);
		Assert::AreEqual(6ULL, pHex->GetDataSize());
		Assert::AreEqual(std::uint8_t { 0 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[0]));
		Assert::AreEqual(std::uint8_t { 4 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[2]));
		Assert::AreEqual(std::uint8_t { 8 }, std::to_integer<std::uint8_t>(virt.GetBuffer()[4]));

		//Save after delete, undo past save, then redo back to save.
		pHex->ClearModified();
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::AreEqual(10ULL, pHex->GetDataSize());
		Assert::IsTrue(pHex->IsModified());
		for (std::uint8_t i = 0; i < 10; ++i) {
			Assert::AreEqual(i, std::to_integer<std::uint8_t>(virt.GetBuffer()[i]));
		}

		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_REDO);
		Assert::AreEqual(6ULL, pHex->GetDataSize());
		Assert::IsFalse(pHex->IsModified());
	}

	TEST_METHOD(UndoStepAndMemoryEviction) {
		const auto pHex = GetHexCtrl();

		//1. Step-count eviction (uzMaxUndoSteps = 4096):
		//Save at initial state (0xFF), then make 4100 discrete 1-byte overwrites ->
		//4 oldest steps (including the save point at index 0) are evicted, leaving 4096 entries.
		CVirtDataResizable virtSmall(std::vector<std::byte>(16, std::byte { 0xFF }));
		pHex->SetData({ .spnData { reinterpret_cast<std::byte*>(nullptr), virtSmall.GetBuffer().size() },
			.pHexVirtData { &virtSmall }, .fMutable { true }, .fResizable { true } });

		pHex->SetRedraw(false);
		for (int i = 0; i < 4100; ++i) {
			const auto bVal = static_cast<std::byte>(i & 0xFE); //Never 0xFF.
			pHex->ModifyData({ .eModifyMode { MODIFY_ONCE }, .spnOperData { &bVal, 1 }, .vecSpan { { 0, 1 } } });
		}
		pHex->SetRedraw(true);

		//Undo the latest step -> reverts from step 4099 (0xFC) to step 4098 (0xFA),
		//and IsModified() remains true because the save point at step 0 was evicted.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::AreEqual(std::uint8_t { 4098 & 0xFE }, std::to_integer<std::uint8_t>(virtSmall.GetBuffer()[0]));
		Assert::IsTrue(pHex->IsModified());

		//2. Memory-budget eviction (s_u32MaxUndoBytes = 64 MB):
		//Save at initial state (0x11), then perform three 30 MB overwrites = 90 MB total ->
		//oldest 30 MB entry (and its save point at index 0) is evicted so total stays <= 64 MB.
		constexpr std::size_t uzChunk30MB { 30U * 1024U * 1024U };
		CVirtDataResizable virtLarge(std::vector<std::byte>(uzChunk30MB, std::byte { 0x11 }));
		pHex->SetData({ .spnData { reinterpret_cast<std::byte*>(nullptr), virtLarge.GetBuffer().size() },
			.pHexVirtData { &virtLarge }, .dwCacheSize { uzChunk30MB }, .fMutable { true }, .fResizable { true } });

		const std::byte bFillA { 0x22 };
		const std::byte bFillB { 0x33 };
		const std::byte bFillC { 0x44 };
		pHex->ModifyData({ .eModifyMode { MODIFY_REPEAT }, .spnOperData { &bFillA, 1 }, .vecSpan { { 0, uzChunk30MB } } });
		pHex->ModifyData({ .eModifyMode { MODIFY_REPEAT }, .spnOperData { &bFillB, 1 }, .vecSpan { { 0, uzChunk30MB } } });
		pHex->ModifyData({ .eModifyMode { MODIFY_REPEAT }, .spnOperData { &bFillC, 1 }, .vecSpan { { 0, uzChunk30MB } } });

		//Only 2 undo entries remain (bFillC and bFillB); bFillA (and the initial save point) was evicted.
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::AreEqual(std::uint8_t { 0x33 }, std::to_integer<std::uint8_t>(virtLarge.GetBuffer()[0]));
		pHex->ExecuteCmd(EHexCmd::CMD_MODIFY_UNDO);
		Assert::AreEqual(std::uint8_t { 0x22 }, std::to_integer<std::uint8_t>(virtLarge.GetBuffer()[0]));
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_UNDO));
		Assert::IsTrue(pHex->IsModified());
	}

	TEST_METHOD(UndoOverflowClearsHistoryAndLosesSavePoint) {
		const auto pHex = GetHexCtrl();
		constexpr std::size_t uzOver64MB { (64U * 1024U * 1024U) + 16U };
		CVirtDataResizable virtHuge(std::vector<std::byte>(uzOver64MB, std::byte { 0xAA }));
		pHex->SetData({ .spnData { reinterpret_cast<std::byte*>(nullptr), virtHuge.GetBuffer().size() },
			.pHexVirtData { &virtHuge }, .dwCacheSize { uzOver64MB }, .fMutable { true }, .fResizable { true } });

		//Make a small undoable edit first.
		const std::byte bSmall { 0xBB };
		pHex->ModifyData({ .eModifyMode { MODIFY_ONCE }, .spnOperData { &bSmall, 1 }, .vecSpan { { 0, 1 } } });
		Assert::IsTrue(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_UNDO));

		//Now perform an edit > 64 MB -> triggers OnOverflow(), clearing undo stack and losing save point.
		const std::byte bBig { 0xCC };
		pHex->ModifyData({ .eModifyMode { MODIFY_REPEAT }, .spnOperData { &bBig, 1 }, .vecSpan { { 0, uzOver64MB } } });
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_UNDO));
		Assert::IsFalse(pHex->IsCmdAvail(EHexCmd::CMD_MODIFY_REDO));
		Assert::IsTrue(pHex->IsModified());

		//Saving again re-establishes a clean baseline.
		pHex->ClearModified();
		Assert::IsFalse(pHex->IsModified());
	}
	};
}