// EMFExplorerView.h : interface of the CEMFExplorerView class
//
// ---------------------------------------------------------------------------
// 为何需要本类（CEMFExplorerView）
// ---------------------------------------------------------------------------
// 在 MFC 文档/视图结构中，视图负责“把文档数据画出来”并处理用户在该区域内的交互。
// 本程序的数据是 EMF（图元文件），因此需要专门的视图类来：
//
//   (1) 绘制 EMF：从文档的 EMFAccess 读取记录，按当前缩放与“绘制到哪条记录”模式
//       用 GDI+ 绘制到客户区，并支持透明网格/白底/无背景等显示方式。
//   (2) 缩放与滚动：继承自 CScrollZoomView，在基类提供的缩放/适应窗口/居中之上，
//       提供 EMF 内容尺寸（GetViewSize）、与主框架“仅绘到选中/悬停记录”的联动。
//   (3) 交互与反馈：鼠标取色（GetCursorColor）、复制到剪贴板、坐标/缩放同步到状态栏、
//       右键菜单、加载 EMF 前后的通知（LoadEMFDataEvent）等。
//
// 若不使用本类而只用通用 CView/CScrollView，则上述 EMF 绘制、背景类型、取色、
// 与主框架记录列表的联动等均需散落或重复实现；本类将“EMF 浏览视图”集中在一处，
// 并与 CEMFExplorerDoc / CMainFrame 配合，由 DocTemplate 通过 RUNTIME_CLASS 创建。
// ---------------------------------------------------------------------------

#pragma once
#include "framework.h"
#include "ScrollZoomView.h"

using CEMFExplorerViewBase = CScrollZoomView;

// 双缓冲绘制开关（当前未启用：WS_EX_COMPOSITED 已足够减轻闪烁）
//#define HANDLE_EXPLORER_VIEW_PAINT_WITH_DOUBLE_BUFFER

/**
 * EMF 浏览视图：负责将当前文档中的 EMF 绘制到客户区，并处理缩放、背景、取色、复制等。
 * 基类 CScrollZoomView 提供滚动与缩放；本类提供 EMF 内容尺寸、绘制与命令/状态栏联动。
 */
class CEMFExplorerView : public CEMFExplorerViewBase
{
protected: // create from serialization only
	CEMFExplorerView() noexcept;
	DECLARE_DYNCREATE(CEMFExplorerView)

// Attributes
public:
	/** 返回当前关联的文档（强类型为 CEMFExplorerDoc*），用于取 EMFAccess 等。 */
	CEMFExplorerDoc* GetDocument() const;

// Operations
public:
	/** 加载 EMF 前后通知：bBefore==true 表示即将加载，false 表示加载结束。用于禁用/恢复绘制或 UI。 */
	void LoadEMFDataEvent(bool bBefore);

// Overrides
public:
	/** 供基类滚动/缩放使用的“内容尺寸”，即当前 EMF 的 bounds（或按“仅绘到某条记录”计算）。 */
	CSize GetViewSize() const override;

	/** 窗口创建前可修改样式等。 */
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

public:
	/** EMF 绘制区域背景类型：无背景 / 透明网格 / 纯白。 */
	enum ImgBackgroundType
	{
		ImgBackgroundTypeNone,             // 不绘制背景
		ImgBackgroundTypeTransparentGrid,   // 透明棋盘格（常用，便于看透明区域）
		ImgBackgroundTypeWhite,             // 白色背景
	};

	ImgBackgroundType GetImgBackgroundType() const { return m_nImgBackgroundType; }
	void SetImgBackgroundType(ImgBackgroundType val);

	/** 当前视图是否属于“子 EMF 窗口”（内嵌 EMF 记录在新窗口中的视图）。 */
	bool IsSubEMFView() const;

	/** 当前鼠标位置下 EMF 的像素颜色（用于状态栏取色显示）。 */
	COLORREF GetCursorColor() const;

#ifndef SHARED_HANDLERS
	/** 重写以在滚动后与主框架/状态栏同步。 */
	BOOL OnScrollBy(CSize sizeScroll, BOOL bDoScroll = TRUE) override;
#endif // SHARED_HANDLERS

	/** 文档中是否有有效 EMF 可绘制。 */
	BOOL HasValidEMFInDoc() const;

protected:
	/** 在指定矩形内绘制透明网格背景。 */
	void DrawTransparentGrid(CDC* pDC, const CRect& rect);

	/** 是否允许缩放（子 EMF 视图等可禁止）。 */
	bool IsZoomAllowed() const override;

	/** 将 Gdi+ 图像以位图形式放入剪贴板（用于“复制”）。 */
	bool PutBitmapToClipboard(Gdiplus::Image* pImg);

#ifndef SHARED_HANDLERS
	/** 缩放后视图尺寸更新完毕，可同步滚动或状态栏。 */
	void OnAfterUpdateZoomedViewSize() override;
	/** 当前“仅绘制到”的记录索引（与主框架绘制模式一致）。 */
	size_t GetDrawToRecordIndex() const;
#endif

// Implementation
public:
	virtual ~CEMFExplorerView();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:
	ImgBackgroundType	m_nImgBackgroundType = ImgBackgroundTypeTransparentGrid;
// Generated message map functions
protected:
#ifdef HANDLE_EXPLORER_VIEW_PAINT_WITH_DOUBLE_BUFFER
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
#endif
	afx_msg void OnPaint();                    // 主绘制入口：背景 + EMF 内容
	afx_msg void OnFilePrintPreview();
#ifndef SHARED_HANDLERS
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
#endif // SHARED_HANDLERS
	afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnUpdateFileNew(CCmdUI* pCmdUI);
	afx_msg void OnUpdateNeedDoc(CCmdUI* pCmdUI);
	afx_msg void OnUpdateNeedClip(CCmdUI* pCmdUI);
	afx_msg void OnEditCopy();                 // 复制 EMF/图像到剪贴板

	afx_msg void OnViewImgBk(UINT nID);        // 切换背景类型（无/网格/白）
	afx_msg void OnUpdateViewImgBk(CCmdUI* pCmdUI);
#ifndef SHARED_HANDLERS
	afx_msg void OnZoomIn();
	afx_msg void OnUpdateZoomIn(CCmdUI* pCmdUI);
	afx_msg void OnZoomOut();
	afx_msg void OnUpdateZoomOut(CCmdUI* pCmdUI);
	afx_msg void OnZoomActualSize();
	afx_msg void OnUpdateZoomActualSize(CCmdUI* pCmdUI);
	afx_msg void OnZoomPresetFactor(UINT nID);
	afx_msg void OnUpdateZoomPresetFactor(CCmdUI* pCmdUI);
#endif
	afx_msg void OnZoomCenter();
	afx_msg void OnUpdateZoomCenter(CCmdUI* pCmdUI);
	afx_msg void OnZoomFitToWindow();
	afx_msg void OnUpdateZoomFitToWindow(CCmdUI* pCmdUI);
	afx_msg void OnZoomFitWidth();
	afx_msg void OnUpdateZoomFitWidth(CCmdUI* pCmdUI);
	afx_msg void OnZoomFitHeight();
	afx_msg void OnUpdateZoomFitHeight(CCmdUI* pCmdUI);
#ifndef SHARED_HANDLERS
	afx_msg void OnUpdateStatusBarCoordinates(CCmdUI* pCmdUI);  // 坐标
	afx_msg void OnUpdateStatusBarZoom(CCmdUI* pCmdUI);        // 缩放比例
#endif

#ifdef SHARED_HANDLERS
	// 预览/缩略图等 Handler 中父窗口非 CFrameWnd，需在此处理菜单弹出以更新状态
	afx_msg void OnInitMenuPopup(CMenu* popup, UINT nIndex, BOOL bSysMenu);
#endif // SHARED_HANDLERS
	DECLARE_MESSAGE_MAP()
};

// 还整了一个优化，DEBUG版本和RELEASE区分写。
#ifndef _DEBUG  // debug version in EMFExplorerView.cpp
inline CEMFExplorerDoc* CEMFExplorerView::GetDocument() const
   { return reinterpret_cast<CEMFExplorerDoc*>(m_pDocument); }
#endif

