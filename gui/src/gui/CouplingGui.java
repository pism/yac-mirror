package gui;

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.KeyEvent;
import java.io.File;

import javax.swing.JFrame;
import javax.swing.JMenu;
import javax.swing.JMenuBar;
import javax.swing.JMenuItem;
import javax.swing.KeyStroke;
import javax.swing.SwingUtilities;

import xml.XmlDomHandler;

public class CouplingGui extends JFrame {
	
	private static final long serialVersionUID = -7711453401208171541L;
	private static final String TITLE = "Coupling GUI";
	
	private XmlDomHandler handler;
	private GuiPanel panel;
	
	public CouplingGui() {
        initMenuBar();
//        initDom();
        
        panel = new GuiPanel();
        getContentPane().add(panel);
        panel.setLayout(null);
        
        setTitle(TITLE);
		setSize(600, 400);
		setLocationRelativeTo(null);	// place at center of screen
		setDefaultCloseOperation(EXIT_ON_CLOSE);	// not hide but exit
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
        
        JMenuItem fileOpen = new JMenuItem("Open");
        fileOpen.setMnemonic(KeyEvent.VK_O);
        fileOpen.setToolTipText("Open XML");
        fileOpen.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_O, ActionEvent.CTRL_MASK));
        fileOpen.addActionListener(new OpenFileChooser(CouplingGui.this));
        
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
	
	private void initDom() {
		handler = new XmlDomHandler("res/xml/component2.xml");
	}
	
//	private void openXML() {
//		final JFileChooser fc = new JFileChooser();
//		fc.showOpenDialog(this);
//		String xmlFile = fc.getSelectedFile().getPath();
//		handler = new XmlDomHandler(xmlFile);
//	}
	
	public void openXML(File xmlFile) {
		String xml = xmlFile.getPath();
		handler = new XmlDomHandler(xml);
		panel.setComponent1(handler.buildComponent());
		panel.paint(getGraphics());
	}
}
