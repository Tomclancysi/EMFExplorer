
// MainFrm.h : interface of the CMainFrame class
//

#pragma once

#ifdef SHARED_HANDLERS
#error Should not include this in handlers
#endif // SHARED_HANDLERS

#include "FileView.h"
#include "PropertiesWnd.h"
#include "ThumbnailWnd.h"

#include "EMFExplorerDoc.h"

#define _ENABLE_STATUS_BAR

class CEMFExplorerView;

using CMainStatusBarBase = CMFCStatusBar;

class CMainStatusBar : public CMainStatusBarBase
{
public:
	enum StatusBarIndex
	{
		StatusBarIndexInfo,
		StatusBarIndexColor,
		StatusBarIndexColorText,
		StatusBarIndexCoord,
		StatusBarIndexZoom,
	};

	static UINT Indicators[];

	BOOL Create(CWnd* pParentWnd);
protected:
	BOOL SetPaneText(int nIndex, LPCTSTR lpszNewText, BOOL bUpdate = TRUE) override;
};

/**
 * 主框架窗口类。
 * 继承自 CFrameWndEx，负责：主窗口外壳、菜单栏/工具栏/状态栏、左侧停靠窗（文件列表/属性/缩略图）、
 * 从文件/剪贴板/子 EMF 加载 EMF、记录列表选中与绘制模式、主题切换等。
 * 由 DocTemplate 通过 RUNTIME_CLASS(CMainFrame) 动态创建。
 */
class CMainFrame : public CFrameWndEx
{
	// 仅由 MFC 文档框架通过 DECLARE_DYNCREATE 创建，构造函数 protected
protected:
	CMainFrame() noexcept;
	DECLARE_DYNCREATE(CMainFrame)

// Attributes
public:
	// （当前无对外属性，文档与视图通过 GetActiveView/GetActiveDocument 获取）

// Operations（对外可调用的操作）
public:
	/** 设置界面主题：TRUE 深色，FALSE 浅色。会更新 Visual Manager 和子窗。 */
	void SetTheme(BOOL bDark);

// Overrides（重写基类以定制行为）
public:
	/** 窗口创建前调用，可修改 CREATESTRUCT（样式、标题等）。 */
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	/** 从资源加载框架：菜单、图标、标题等。nIDResource 通常为 IDR_MAINFRAME。 */
	virtual BOOL LoadFrame(UINT nIDResource, DWORD dwDefaultStyle = WS_OVERLAPPEDWINDOW | FWS_ADDTOTITLE, CWnd* pParentWnd = nullptr, CCreateContext* pContext = nullptr);

	/** 从内存数据加载 EMF 到当前文档（如粘贴、从剪贴板打开）。type 表示来源：FromClipboard / FromEMFRecord 等。 */
	BOOL LoadEMFFromData(const std::vector<emfplus::u8t>& data, CEMFExplorerDoc::EMFType type);

	/** 加载 EMF 前后通知：bBefore==TRUE 表示即将加载（可禁用 UI），FALSE 表示加载结束。由 CEMFDocTemplate::OpenDocumentFile 调用。 */
	virtual void LoadEMFDataEvent(bool bBefore);

	/** 是否为“子 EMF 窗口”（CSubEMFFrame）。主框架返回 false，子 EMF 框架重写为 true。 */
	virtual bool IsSubEMFFrame() const { return false; }

	/** 当前“绘制到”的记录索引（用于“仅绘制到选中/悬停记录”模式）。无效时可为 size_t(-1) 或由实现约定。 */
	size_t GetDrawToRecordIndex() const;

	/** 在记录列表中选中指定索引的记录，并刷新视图与属性窗。 */
	void SelectRecord(size_t index);
// Implementation
public:
	virtual ~CMainFrame();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

	/** 内部用：根据当前应用主题刷新界面（深色/浅色）。 */
	void OnChangeTheme();

	/** 检查剪贴板中是否有 EMF 数据，用于决定“粘贴”是否可用。 */
	BOOL CheckClipboardForEMF() const;

private:
	/** 根据记录索引更新视图显示（高亮/仅绘制到该记录等）。bHover 表示是否为悬停而非正式选中。 */
	bool UpdateViewOnSelRecord(int index, BOOL bHover = FALSE);
	/** 获取当前活动的 EMF 视图，可能为 nullptr。 */
	CEMFExplorerView* CheckGetActiveView() const;
	/** 当前是否需要对列表悬停进行通知（与绘制模式、选项相关）。 */
	bool NeedListHoverNotification() const;

protected:  // 内嵌的控制条与停靠窗（主界面 UI 组成）
	CMFCMenuBar       m_wndMenuBar;     // 菜单栏
	CMFCToolBar       m_wndToolBar;     // 工具栏
	CMainStatusBar    m_wndStatusBar;   // 状态栏（信息/颜色/坐标/缩放等）
	CMFCToolBarImages m_UserImages;     // 用户/自定义工具栏图标
	CFileView         m_wndFileView;    // 左侧停靠：文件列表
	CPropertiesWnd    m_wndProperties;  // 左侧停靠：属性窗口（当前记录/字段）
	CThumbnailWnd     m_wndThumbnail;   // 左侧停靠：缩略图

	/** 视图“绘制到”模式：全部记录 / 仅选中记录 / 仅悬停记录。 */
	enum DrawToType
	{
		DrawToAll,        // 绘制全部 EMF 记录
		DrawToSelection,  // 仅绘制当前选中的记录
		DrawToHover,      // 仅绘制当前悬停的记录
	};

	DrawToType GetDrawToSelection() const { return m_nDrawToType; }

	DrawToType   m_nDrawToType = DrawToAll;   // 当前绘制模式
	BOOL         m_bUpdatePropOnHover = FALSE; // 是否在悬停时即更新属性窗（否则仅选中时更新）

// 消息映射：窗口与命令处理
protected:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg LRESULT OnChangeVisualManager(WPARAM wParam, LPARAM lParam);
	afx_msg void OnViewCustomize();
	afx_msg void OnEditPaste();
	afx_msg void OnUpdateEditPaste(CCmdUI* pCmdUI);
	afx_msg void OnViewThemeDark();
	afx_msg void OnViewThemeLight();
	afx_msg void OnUpdateViewThemeDark(CCmdUI* pCmdUI);
	afx_msg void OnUpdateViewThemeLight(CCmdUI* pCmdUI);

	afx_msg LRESULT OnToolbarCreateNew(WPARAM wp, LPARAM lp);
	afx_msg LRESULT OnSelectRecordItem(WPARAM wp, LPARAM lp);   // 记录列表选中/高亮
	afx_msg LRESULT OnCanOpenRecordItem(WPARAM wp, LPARAM lp); // 是否可打开该记录（如内嵌 EMF）
	afx_msg LRESULT OnOpenRecordItem(WPARAM wp, LPARAM lp);    // 打开该记录（如在新窗口打开子 EMF）
	afx_msg LRESULT OnViewUpdateSizeScroll(WPARAM wp, LPARAM lp); // 视图尺寸/滚动变化后同步

	afx_msg void OnUpdateStatusBarColorText(CCmdUI* pCmdUI);

	afx_msg void OnViewDrawToSelection();
	afx_msg void OnUpdateViewDrawToSelection(CCmdUI* pCmdUI);
	afx_msg void OnViewDrawToHover();
	afx_msg void OnUpdateViewDrawToHover(CCmdUI* pCmdUI);
	afx_msg void OnViewUpdatePropOnHover();
	afx_msg void OnUpdateViewUpdatePropOnHover(CCmdUI* pCmdUI);
	DECLARE_MESSAGE_MAP()

	/** 创建并布局各停靠窗（FileView / Properties / Thumbnail）。 */
	BOOL CreateDockingWindows();
	/** 设置停靠窗图标（高色/低色）。 */
	void SetDockingWindowIcons(BOOL bHiColorIcons);
};


