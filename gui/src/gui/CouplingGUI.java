package gui;

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.KeyEvent;

import javax.swing.JFileChooser;
import javax.swing.JFrame;
import javax.swing.JMenu;
import javax.swing.JMenuBar;
import javax.swing.JMenuItem;
import javax.swing.KeyStroke;
import javax.swing.SwingUtilities;

import xml.XmlDomHandler;

public class CouplingGUI extends JFrame {
	
	private static final long serialVersionUID = -7711453401208171541L;
	private static final String TITLE = "Coupling GUI";
	
	private XmlDomHandler handler;
	
	public CouplingGUI() {
        initMenuBar();
//        initDom();
        
        Panel panel = new Panel(handler);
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
				CouplingGUI gui = new CouplingGUI();
				gui.setVisible(true);
			}
		});
	}

	private void initMenuBar() {
		JMenuBar menuBar = new JMenuBar();
//		ImageIcon iconNew = new ImageIcon(getClass().getResource("new.png"));
//        ImageIcon iconOpen = new ImageIcon(getClass().getResource("open.png"));
//        ImageIcon iconSave = new ImageIcon(getClass().getResource("save.png"));
//        ImageIcon iconExit = new ImageIcon(getClass().getResource("exit.png"));
        
        JMenu fileMenu = new JMenu("File");
        fileMenu.setMnemonic(KeyEvent.VK_F);
        
//        JMenu importMenu = new JMenu("Import");
//        importMenu.setMnemonic(KeyEvent.VK_M);
        
//        JMenuItem newsf = new JMenuItem("Import newsfeed list...");
//        JMenuItem bookm = new JMenuItem("Import bookmarks...");
//        JMenuItem mail = new JMenuItem("Import mail...");
//        importMenu.add(newsf);
//        importMenu.add(bookm);
//        importMenu.add(mail);
        
        JMenuItem fileNew = new JMenuItem("New");
        fileNew.setMnemonic(KeyEvent.VK_N);
        
        JMenuItem fileOpen = new JMenuItem("Open");
        fileNew.setMnemonic(KeyEvent.VK_O);
        fileNew.setToolTipText("Open XML");
        fileNew.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_O, ActionEvent.CTRL_MASK));
        fileNew.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				openXML();
			}
		});
        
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
		
		fileMenu.add(fileNew);
        fileMenu.add(fileOpen);
        fileMenu.add(fileSave);
//        fileMenu.addSeparator();
//        fileMenu.add(importMenu);
        fileMenu.addSeparator();
        fileMenu.add(fileExit);
        
        menuBar.add(fileMenu);
        setJMenuBar(menuBar);
	}
	
	private void initDom() {
		handler = new XmlDomHandler("res/xml/component2.xml");
	}
	
	private void openXML() {
		final JFileChooser fc = new JFileChooser();
		fc.showOpenDialog(this);
		String xmlFile = fc.getSelectedFile().getPath();
		handler = new XmlDomHandler(xmlFile);
	}
}
