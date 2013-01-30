package gui;

import java.awt.BorderLayout;
import java.awt.Component;
import java.awt.FlowLayout;

import javax.swing.BoxLayout;
import javax.swing.ButtonGroup;
import javax.swing.JButton;
import javax.swing.JComboBox;
import javax.swing.JDialog;
import javax.swing.JLabel;
import javax.swing.JOptionPane;
import javax.swing.JPanel;
import javax.swing.JRadioButton;
import javax.swing.JTabbedPane;
import javax.swing.border.EmptyBorder;

/**
 * TODO: event handler for button clicks
 * 
 * @author teresa
 *
 */
public class TransientCouplingDialog extends JDialog {

	private static final long serialVersionUID = 4524241296615105726L;

	private static final String[] interpolations = { "none selected",
			"bilinear", "bicubic", "average", "nearest_neighbor",
			"n-nearest_neighbor", "conservative", "no_value", "fixed_value",
			"user_defined", "index_based" };

	private String transientStandardName;
	private String grids;

	public TransientCouplingDialog(String transientStandardName, String grid1,
			String grid2) {
		super();
		this.transientStandardName = transientStandardName;
		grids = grid1 + " --> " + grid2;

		JPanel optionPane1 = createInterpolationOptionPanel();
		JOptionPane optionPane2 = new JOptionPane(grids);
		JOptionPane optionPane3 = new JOptionPane(grids);

		setTitle("Coupling " + transientStandardName);

		JTabbedPane tabbedPane = new JTabbedPane();
		tabbedPane.addTab("Interpolation", optionPane1);
		tabbedPane.addTab("Timestep", optionPane2);
		tabbedPane.addTab("More", optionPane3);
		setContentPane(tabbedPane);
	}

	private JPanel createInterpolationOptionPanel() {
		JPanel panel = new JPanel();
		panel.setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createInterpolationHeadlinePanel();

		// center
		JPanel center = createInterpolationCenterPanel();

		// center: interpolation methods
		JPanel interpolationMethods = createInterpolationMethodOptionsPanel();
		center.add(interpolationMethods);

		JPanel bottom = createInterpolationBottomPanel();

		panel.add(top, BorderLayout.PAGE_START);
		panel.add(center, BorderLayout.CENTER);
		panel.add(bottom, BorderLayout.PAGE_END);
		return panel;
	}

	private JPanel createInterpolationHeadlinePanel() {
		JPanel headlinePanel = new JPanel();
		headlinePanel.setLayout(new BoxLayout(headlinePanel,
				BoxLayout.PAGE_AXIS));
		headlinePanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		JLabel label = new JLabel("Interpolation for transient \n'"
				+ transientStandardName + "'");
		JLabel gridsLabel = new JLabel("with grids " + grids);
		headlinePanel.add(label);
		headlinePanel.add(gridsLabel);
		return headlinePanel;
	}
	
	private static JPanel createInterpolationCenterPanel() {
		JPanel centerPanel = new JPanel();
		centerPanel.setLayout(new BoxLayout(centerPanel, BoxLayout.PAGE_AXIS));
		centerPanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		return centerPanel;
	}

	@SuppressWarnings("unused")
	private static JPanel createInterpolationDoneByPanel() {
		// the panel and its layout
		JPanel interpolationDoneByPanel = new JPanel();
		interpolationDoneByPanel.setLayout(new BoxLayout(
				interpolationDoneByPanel, BoxLayout.PAGE_AXIS));
		// interpolationDoneByPanel.setBorder(BorderFactory
		// .createLineBorder(Color.LIGHT_GRAY));

		// label text
		JLabel doneByLabel = new JLabel("Interpolation done by \n");
		doneByLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		doneByLabel.setBorder(new EmptyBorder(5, 5, 5, 5));

		// radio buttons
		JPanel radioButtons = new JPanel();
		radioButtons.setLayout(new FlowLayout());
		JRadioButton sourceButton = new JRadioButton("source");
		JRadioButton targetButton = new JRadioButton("target");
		ButtonGroup group = new ButtonGroup();
		group.add(sourceButton);
		group.add(targetButton);
		radioButtons.add(sourceButton);
		radioButtons.add(targetButton);

		// add elements to panel
		interpolationDoneByPanel.add(doneByLabel);
		interpolationDoneByPanel.add(radioButtons);
		return interpolationDoneByPanel;
	}
	
	private static JPanel createInterpolationMethodOptionsPanel() {		
		// the panel and its layout
		JPanel interpolationMethods = new JPanel();
		interpolationMethods.setLayout(new BoxLayout(interpolationMethods,
				BoxLayout.PAGE_AXIS));
		
		// label
		JLabel chooseLabel = new JLabel(
				"Choose preferred interpolation method.");
		chooseLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		chooseLabel.setBorder(new EmptyBorder(5, 5, 0, 5));
		interpolationMethods.add(chooseLabel);
		
		// option 1
		JPanel option1 = new JPanel();
		JLabel option1Label = new JLabel("Option 1: ");
		option1.add(option1Label);
		JComboBox<String> interpolationList1 = new JComboBox<String>(
				interpolations);
		interpolationList1.setSelectedIndex(0);
		interpolationList1.setBorder(new EmptyBorder(5, 5, 5, 5));
		option1.add(interpolationList1);
		
		// option 2
		JPanel option2 = new JPanel();
		JLabel option2Label = new JLabel("Option 2: ");
		option2.add(option2Label);
		JComboBox<String> interpolationList2 = new JComboBox<String>(
				interpolations);
		interpolationList2.setSelectedIndex(0);
		interpolationList2.setBorder(new EmptyBorder(5, 5, 5, 5));
		option2.add(interpolationList2);
		
		// option 3
		JPanel option3 = new JPanel();
		JLabel option3Label = new JLabel("Option 3: ");
		option3.add(option3Label);
		JComboBox<String> interpolationList3 = new JComboBox<String>(
				interpolations);
		interpolationList3.setSelectedIndex(0);
		interpolationList3.setBorder(new EmptyBorder(5, 5, 5, 5));
		option3.add(interpolationList3);

		// button for adding more options
		JButton newButton = new JButton("Add more interpolations");
		newButton.setAlignmentX(Component.CENTER_ALIGNMENT);

		// add elements to panel
		interpolationMethods.add(option1);
		interpolationMethods.add(option2);
		interpolationMethods.add(option3);
		interpolationMethods.add(newButton);
		return interpolationMethods;
	}
	
	private static JPanel createInterpolationBottomPanel() {
		JPanel bottom = new JPanel();
		JButton okButton = new JButton("Save");
		bottom.add(okButton);
		return bottom;
	}
}
