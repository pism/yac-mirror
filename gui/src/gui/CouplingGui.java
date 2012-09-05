package gui;

import java.awt.Color;
import java.awt.GridLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.KeyEvent;

import javax.swing.BorderFactory;
import javax.swing.JComponent;
import javax.swing.JFrame;
import javax.swing.JLayeredPane;
import javax.swing.JMenu;
import javax.swing.JMenuBar;
import javax.swing.JMenuItem;
import javax.swing.JPanel;
import javax.swing.KeyStroke;
import javax.swing.SwingUtilities;

public class CouplingGui extends JFrame {

	private static final long serialVersionUID = -7711453401208171541L;
	private static final String TITLE = "Coupling GUI";
	private static final String DEFAULT_TITLE_COMPONENT1 = "Component 1";
	private static final String DEFAULT_TITLE_COMPONENT2 = "Component 2";
	private static final int MARGIN = 10;
	
	private ConnectionsPanel connectionsPanel;
	private JPanel componentsPanel;

	public CouplingGui() {
		initMenuBar();
		
//		getContentPane().setLayout(new GridLayout(1, 2, MARGIN, MARGIN));
//		((JComponent) getContentPane()).setBorder(BorderFactory
//				.createEmptyBorder(MARGIN, MARGIN, MARGIN, MARGIN));
		
		JLayeredPane layeredPane = new JLayeredPane();
		
		componentsPanel = new JPanel(new GridLayout(1, 2, MARGIN, MARGIN));
		componentsPanel.setBorder(BorderFactory.createEmptyBorder(MARGIN,
				MARGIN, MARGIN, MARGIN));
		
		ComponentPanel component1 = new ComponentPanel(
				DEFAULT_TITLE_COMPONENT1, ComponentPanel.Align.LEFT);
		ComponentPanel component2 = new ComponentPanel(
				DEFAULT_TITLE_COMPONENT2, ComponentPanel.Align.RIGHT);
//		getContentPane().add(component1);
//		getContentPane().add(component2);
		
		componentsPanel.add(component1);
		componentsPanel.add(component2);
		
		// TODO transparency
		
//		component1.setOpaque(false);
//		component2.setOpaque(false);
//		componentsPanel.setOpaque(false);
		
		connectionsPanel = new ConnectionsPanel();
		connectionsPanel.setOpaque(false);
		connectionsPanel.setBackground(new Color(1f, 0f, 0f, 0.2f));
		connectionsPanel.addLine(5, 5, 50, 50);
		
//		layeredPane.add(connectionsPanel, new Integer(0));
//		layeredPane.add(componentsPanel, 1);
//		getContentPane().add(layeredPane);
		
		getContentPane().add(componentsPanel, 0);
//		getContentPane().add(connectionsPanel, 1);

		setTitle(TITLE);
		setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
		setSize(600, 400);
	}

	public static void main(String[] args) {
		SwingUtilities.invokeLater(new Runnable() {
			@Override
			public void run() {
				CouplingGui gui = new CouplingGui();
				gui.setVisible(true);
			}
		});
	}

	private void initMenuBar() {
		JMenuBar menuBar = new JMenuBar();

		// TODO remove unused menu items

		JMenu fileMenu = new JMenu("File");
		fileMenu.setMnemonic(KeyEvent.VK_F);

		// TODO 1 for each component; open component xml file
		JMenuItem fileOpen = new JMenuItem("Open");
		fileOpen.setMnemonic(KeyEvent.VK_O);
		fileOpen.setToolTipText("Open XML");
		fileOpen.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_O,
				ActionEvent.CTRL_MASK));
//		fileOpen.addActionListener(new OpenFileChooser(CouplingGui.this));

		JMenuItem fileSave = new JMenuItem("Save");
		fileSave.setMnemonic(KeyEvent.VK_S);

		JMenuItem fileExit = new JMenuItem("Exit");
		fileExit.setMnemonic(KeyEvent.VK_C);
		fileExit.setToolTipText("Exit application");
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
