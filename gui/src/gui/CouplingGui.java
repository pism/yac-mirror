package gui;

import java.awt.BorderLayout;
import java.awt.GridBagLayout;
import java.awt.GridLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.KeyEvent;

import javax.swing.BorderFactory;
import javax.swing.JFrame;
import javax.swing.JLabel;
import javax.swing.JMenu;
import javax.swing.JMenuBar;
import javax.swing.JMenuItem;
import javax.swing.JPanel;
import javax.swing.KeyStroke;
import javax.swing.SwingUtilities;

import util.Align;

import controller.GuiController;

public class CouplingGui extends JFrame {

	private static final long serialVersionUID = -3574101729200493910L;
	
	// menu indices
	private static final int MENU_FILE_INDEX = 0;
	private static final int MENU_OPEN_INDEX = 0;
	private static final int MENU_SAVE_INDEX = 1;
	private static final int MENU_SAVE_AS_INDEX = 2;
	private static final int MENU_EXIT_INDEX = 4;
	
	// menu labels
	private static final String MENU_FILE = "File";
	private static final String MENU_OPEN = "Open...";
	private static final String MENU_SAVE = "Save";
	private static final String MENU_SAVE_AS = "Save as...";
	private static final String MENU_EXIT = "Exit";
	private static final String MENU_OPEN_TOOLTIP = "Open component XML";
	private static final String MENU_SAVE_TOOLTIP = "Save current coupling";
	private static final String MENU_SAVE_AS_TOOLTIP = "Save coupling as...";
	private static final String MENU_EXIT_TOOLTIP = "Exit application";
	
	// GUI properties
	private static final String TITLE = "Coupling GUI";
	private static final int MARGIN = 10;
	
	private JPanel menuPanel;
	private JPanel contentPanel;
	private JPanel settingsPanel;
	private ComponentPanel componentPanelLeft;
	private ComponentPanel componentPanelRight;
	private ConnectionsGlassPane glassPane;
	private GuiController guiController;

	/**
	 * Initializes AWT/Swing GUI, draws content, and shows GUI.
	 */
	public void createAndShowGui() {
		
		JPanel base = new JPanel();
		base.setLayout(new BorderLayout());
		setContentPane(base);
		
		// init window
		setTitle(TITLE);
		setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
		setSize(700, 480);
		setLocationRelativeTo(null);
		
		// init menu bar
		menuPanel = new MenuPanel();
//		menuPanel.setBorder(BorderFactory.createEmptyBorder(MARGIN, MARGIN, 
//				MARGIN, MARGIN));
		base.add(menuPanel, BorderLayout.PAGE_START);
		
		// init content panel
		contentPanel = new JPanel();
		contentPanel.setLayout(new GridLayout(1, 2, MARGIN, MARGIN));
		contentPanel.setBorder(BorderFactory.createEmptyBorder(MARGIN,
				MARGIN, MARGIN, MARGIN));
		base.add(contentPanel, BorderLayout.CENTER);
		
		// init component panels
		componentPanelLeft = new ComponentPanel(Align.LEFT);
		componentPanelRight = new ComponentPanel(Align.RIGHT);
		contentPanel.add(componentPanelLeft);
		contentPanel.add(componentPanelRight);
		
		// general settings
		settingsPanel = new SettingsPanel();
		base.add(settingsPanel, BorderLayout.PAGE_END);
		settingsPanel.setVisible(false);
		
		// init glass pane
		glassPane = new ConnectionsGlassPane();
		setGlassPane(glassPane);
		glassPane.setVisible(true);
		
		// init model and controller
		guiController = GuiController.getInstance();
		guiController.registerCouplingGui(this);
		initMenuBar();
		
		// set visible		
		setVisible(true);
	}
	
	public ConnectionsGlassPane getGlassPane() {
		return glassPane;
	}
	
	/**
	 * @return JPanel that holds all children GUI elements
	 */
	public JPanel getContentPanel() {
		return contentPanel;
	}
	
	public ComponentPanel getComponentPanel(Align align) {
		if (align.isLeft()) {
			return componentPanelLeft;
		}
		return componentPanelRight;
	}
	
	/**
	 * Enables menu item "Save".
	 */
	public void enableMenuFileSave() {
		getJMenuBar().getMenu(MENU_FILE_INDEX).getItem(MENU_SAVE_INDEX)
				.setEnabled(true);
	}
	
	/**
	 * Enables menu item "Save as".
	 */
	public void enableMenuFileSaveAs() {
		getJMenuBar().getMenu(MENU_FILE_INDEX).getItem(MENU_SAVE_AS_INDEX)
				.setEnabled(true);
	}
	
	/**
	 * Disables menu item "Save".
	 */
	public void disableMenuFileSave() {
		getJMenuBar().getMenu(MENU_FILE_INDEX).getItem(MENU_SAVE_INDEX)
				.setEnabled(false);
	}
	
	/**
	 * Disables menu item "Save as".
	 */
	public void disableMenuFileSaveAs() {
		getJMenuBar().getMenu(MENU_FILE_INDEX).getItem(MENU_SAVE_AS_INDEX)
				.setEnabled(false);
	}
	
	/**
	 * Shows hidden settings panel.
	 */
	public void showSettings() {
		settingsPanel.setVisible(true);
	}
	
	/**
	 * Launches GUI.
	 */
	public static void main(String[] args) {
		SwingUtilities.invokeLater(new Runnable() {
			@Override
			public void run() {
				CouplingGui gui = new CouplingGui();
				gui.createAndShowGui();
			}
		});
	}
	
	/**
	 * Defines menu entries.
	 */
	private void initMenuBar() {
		JMenuBar menuBar = new JMenuBar();
		
		// Main menu entries
		JMenu fileMenu = new JMenu(MENU_FILE);
		fileMenu.setMnemonic(KeyEvent.VK_F);
		
		// File -> Open
		JMenuItem fileOpen = new JMenuItem(MENU_OPEN);
		fileOpen.setToolTipText(MENU_OPEN_TOOLTIP);
		fileOpen.setMnemonic(KeyEvent.VK_O);
		fileOpen.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_O,
				ActionEvent.CTRL_MASK));
		fileOpen.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				guiController.openCoupling();
			}
		});
		
		// File -> Save
		JMenuItem fileSave = new JMenuItem(MENU_SAVE);
		fileSave.setToolTipText(MENU_SAVE_TOOLTIP);
		fileSave.setMnemonic(KeyEvent.VK_S);
		fileSave.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_S,
				ActionEvent.CTRL_MASK));
		fileSave.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				guiController.saveCoupling();
			}
		});
		fileSave.setEnabled(false);
		
		// File -> Save as
		JMenuItem fileSaveAs = new JMenuItem(MENU_SAVE_AS);
		fileSaveAs.setToolTipText(MENU_SAVE_AS_TOOLTIP);
		fileSaveAs.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				guiController.saveCouplingAs();
			}
		});
		fileSaveAs.setEnabled(false);
		
		// File -> Exit
		JMenuItem fileExit = new JMenuItem(MENU_EXIT);
		fileExit.setMnemonic(KeyEvent.VK_C);
		fileExit.setToolTipText(MENU_EXIT_TOOLTIP);
		fileExit.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_W,
				ActionEvent.CTRL_MASK));
		fileExit.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent event) {
				System.exit(0);
			}
		});
		
		fileMenu.add(fileOpen, MENU_OPEN_INDEX);
		fileMenu.add(fileSave, MENU_SAVE_INDEX);
		fileMenu.add(fileSaveAs, MENU_SAVE_AS_INDEX);
		fileMenu.addSeparator();
		fileMenu.add(fileExit, MENU_EXIT_INDEX);

		menuBar.add(fileMenu, MENU_FILE_INDEX);
		setJMenuBar(menuBar);
	}
	
}
