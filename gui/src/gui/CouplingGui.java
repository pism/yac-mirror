/**
 * @file CouplingGui.java
 *
 * @copyright Copyright  (C)  2013 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * @version 1.0
 * @author Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/>.
 */

package gui;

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

import util.Align;
import util.XmlDomHandler;

/**
 * Main class of CouplingGUI.<br>
 *
 * Frame that holds ComponentPanels.
 */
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
	
	private GuiController guiController;
	private JPanel contentPanel;
	private File savedContent;	// TODO put into GuiController
	private ComponentPanel componentLeft;
	private ComponentPanel componentRight;
	
	public CouplingGui() {
		initMenuBar();
	}
	
	/**
	 * Initializes AWT/Swing GUI, draws content, and shows GUI.
	 */
	public void createAndShowGUI() {
		guiController = GuiController.getInstance();
		contentPanel = new JPanel();
				
		contentPanel.setLayout(new GridLayout(1, 2, MARGIN, MARGIN));
		contentPanel.setBorder(BorderFactory.createEmptyBorder(MARGIN,
				MARGIN, MARGIN, MARGIN));
		componentLeft = new ComponentPanel(DEFAULT_TITLE_COMPONENT1, 
				Align.LEFT);
		componentRight = new ComponentPanel(DEFAULT_TITLE_COMPONENT2,
				Align.RIGHT);
		contentPanel.add(componentLeft);
		contentPanel.add(componentRight);
		
		setGlassPane(guiController.getGlassPane());
		guiController.setGlassPaneVisible();
		
		setContentPane(contentPanel);
		setTitle(TITLE);
		setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
		setSize(600, 400);
		setLocationRelativeTo(null);
		setVisible(true);
		guiController.registerCouplingGui(this);
	}
	
	/**
	 * Returns the component panel of the side given by align.
	 * 
	 * @param align LEFT or RIGHT
	 * @return Component of left or right side
	 */
	public ComponentPanel getComponentPanel(Align align) {
		switch (align) {
		case LEFT:
			return componentLeft;
		case RIGHT:
			return componentRight;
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
		fileOpen.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				XmlDomHandler.openCoupling(contentPanel);
			}
		});

		// File -> Save
		JMenuItem fileSave = new JMenuItem(MENU_SAVE);
		fileSave.setMnemonic(KeyEvent.VK_S);
		fileSave.setToolTipText(MENU_SAVE_TOOLTIP);
		fileSave.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_S,
				ActionEvent.CTRL_MASK));
		fileSave.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				// TODO only if state == fully loaded
				guiController.saveCoupling();
//				XmlDomHandler.saveCurrentCoupling(componentLeft, componentRight,
//						savedContent);
			}
		});
		// TODO save (save as)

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
	
}
