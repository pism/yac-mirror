package gui;

import gui.ComponentPanel.Align;
import gui.ComponentPanel.TransientPanel;

import java.awt.GridLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.KeyEvent;
import java.io.File;

import javax.swing.BorderFactory;
import javax.swing.JFileChooser;
import javax.swing.JFrame;
import javax.swing.JMenu;
import javax.swing.JMenuBar;
import javax.swing.JMenuItem;
import javax.swing.JPanel;
import javax.swing.KeyStroke;
import javax.swing.SwingUtilities;
import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.parsers.ParserConfigurationException;
import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerConfigurationException;
import javax.xml.transform.TransformerException;
import javax.xml.transform.TransformerFactory;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.stream.StreamResult;

import org.w3c.dom.Document;
import org.w3c.dom.Element;

import util.CouplingXMLBuilder;

public class CouplingGui extends JFrame {

	private static final long serialVersionUID = -7711453401208171541L;
	private static final String MENU_FILE = "File";
	private static final String MENU_OPEN = "Open...";
	private static final String MENU_SAVE = "Save...";
	private static final String MENU_EXIT = "Exit";
	private static final String MENU_OPEN_TOOLTIP = "Open component XML";
	private static final String MENU_SAVE_TOOLTIP = "Save current coupling";
	private static final String MENU_EXIT_TOOLTIP = "Exit application";
	private static final String TITLE = "Coupling GUI";
	private static final String DEFAULT_TITLE_COMPONENT1 = "Component 1";
	private static final String DEFAULT_TITLE_COMPONENT2 = "Component 2";
	private static final int MARGIN = 10;
	private static final int NONE = -1;
	
	private File savedContent;
	private ConnectionsGlassPane glassPane;
	private ComponentPanel componentLeft;
	private ComponentPanel componentRight;
	private int lastSelectedTransientLeft;
	private int lastSelectedTransientRight;
	
	public CouplingGui() {
		initMenuBar();
		lastSelectedTransientLeft = NONE;
		lastSelectedTransientRight = NONE;
	}
	
	public void createAndShowGUI() {
		JPanel contentPanel = new JPanel();
		glassPane = new ConnectionsGlassPane();
				
		contentPanel.setLayout(new GridLayout(1, 2, MARGIN, MARGIN));
		contentPanel.setBorder(BorderFactory.createEmptyBorder(MARGIN,
				MARGIN, MARGIN, MARGIN));
		componentLeft = new ComponentPanel(this, DEFAULT_TITLE_COMPONENT1,
				ComponentPanel.Align.LEFT);
		componentRight = new ComponentPanel(this, DEFAULT_TITLE_COMPONENT2,
				ComponentPanel.Align.RIGHT);
		contentPanel.add(componentLeft);
		contentPanel.add(componentRight);
		
		setGlassPane(glassPane);
		glassPane.setVisible(true);
		
		setContentPane(contentPanel);
		setTitle(TITLE);
		setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
		setSize(600, 400);
		setLocationRelativeTo(null);
		setVisible(true);
	}
	
	public void drawLine(int x1, int y1, int x2, int y2) {
		glassPane.addLine(x1, y1, x2, y2);
	}
	
	public void removeLines(int x, int y) {
		glassPane.removeLinesAt(x, y);
	}
	
	public void setLastSelectedTransient(int index, Align align) {
		switch (align) {
		case LEFT:
			lastSelectedTransientLeft = index;
			break;
		case RIGHT:
			lastSelectedTransientRight = index;
			break;
		default:
			break;
		}
	}
	
	public void resetSelectedTransients() {
		lastSelectedTransientLeft = NONE;
		lastSelectedTransientRight = NONE;
	}
	
	public boolean hasSelectedTransient(Align align) {
		switch (align) {
		case LEFT:
			if (lastSelectedTransientLeft == NONE) {
				return false;
			} else {
				return true;
			}
		case RIGHT:
			if (lastSelectedTransientRight == NONE) {
				return false;
			} else {
				return true;
			}
		default:
			return false;
		}
	}
	
	public int getSelectedTransient(Align align) {
		switch (align) {
		case LEFT:
			return lastSelectedTransientLeft;
		case RIGHT:
			return lastSelectedTransientRight;
		default:
			return NONE;
		}
	}
	
	public TransientPanel getLastSelectedConnection(Align align) {
		if (!hasSelectedTransient(align)) return null;
		switch (align) {
		case LEFT:			
			return componentLeft.getTransientPanel(lastSelectedTransientLeft);
		case RIGHT:
			return componentRight.getTransientPanel(lastSelectedTransientRight);
		default:
			return null;
		}
	}

	/**
	 * Launches GUI.
	 */
	public static void main(String[] args) {
		SwingUtilities.invokeLater(new Runnable() {
			@Override
			public void run() {
				CouplingGui gui = new CouplingGui();
				gui.createAndShowGUI();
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
		fileOpen.setMnemonic(KeyEvent.VK_O);
		fileOpen.setToolTipText(MENU_OPEN_TOOLTIP);
		fileOpen.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_O,
				ActionEvent.CTRL_MASK));

		// File -> Save
		JMenuItem fileSave = new JMenuItem(MENU_SAVE);
		fileSave.setMnemonic(KeyEvent.VK_S);
		fileSave.setToolTipText(MENU_SAVE_TOOLTIP);
		fileSave.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_S,
				ActionEvent.CTRL_MASK));
		fileSave.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				saveCurrentCoupling();
			}
		});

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

		fileMenu.add(fileOpen);
		fileMenu.add(fileSave);
		fileMenu.addSeparator();
		fileMenu.add(fileExit);

		menuBar.add(fileMenu);
		setJMenuBar(menuBar);
	}

	private void saveCurrentCoupling() {
		CouplingXMLBuilder.saveCurrentCoupling(componentLeft, componentRight,
				savedContent);		
	}
	
}
